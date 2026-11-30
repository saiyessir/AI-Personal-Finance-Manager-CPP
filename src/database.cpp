#include "database.hpp"
#include "classifier.hpp"
#include <stdexcept>
#include <filesystem>
#include <cmath>
using nlohmann::json;
static void check(int rc, sqlite3* db) {
    if (rc != SQLITE_OK && rc != SQLITE_DONE && rc != SQLITE_ROW) throw std::runtime_error(sqlite3_errmsg(db));
}
static void exec(sqlite3* db, const char* sql) {
    char* err=nullptr;
    if (sqlite3_exec(db,sql,nullptr,nullptr,&err)!=SQLITE_OK) {
        std::string message=err?err:"SQLite error"; sqlite3_free(err); throw std::runtime_error(message);
    }
}
Database::Database(const std::string& path) {
    std::filesystem::path p(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    if (sqlite3_open(path.c_str(),&db_)!=SQLITE_OK) throw std::runtime_error("Could not open SQLite database");
    sqlite3_busy_timeout(db_,3000); initialize();
}
Database::~Database(){ if(db_) sqlite3_close(db_); }
void Database::initialize(){
    exec(db_,"PRAGMA journal_mode=WAL;");
    exec(db_,R"SQL(CREATE TABLE IF NOT EXISTS transactions(
      id INTEGER PRIMARY KEY AUTOINCREMENT, description TEXT NOT NULL,
      amount REAL NOT NULL CHECK(amount>0), type TEXT NOT NULL CHECK(type IN ('income','expense')),
      category TEXT NOT NULL, date TEXT NOT NULL, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
      CREATE INDEX IF NOT EXISTS idx_transactions_date ON transactions(date);)SQL");
}
json Database::allTransactions(){
    std::lock_guard lock(mutex_); sqlite3_stmt* st=nullptr;
    check(sqlite3_prepare_v2(db_,"SELECT id,description,amount,type,category,date FROM transactions ORDER BY date DESC,id DESC",-1,&st,nullptr),db_);
    json out=json::array();
    while(sqlite3_step(st)==SQLITE_ROW) out.push_back({
      {"id",sqlite3_column_int(st,0)},
      {"description",reinterpret_cast<const char*>(sqlite3_column_text(st,1))},
      {"amount",sqlite3_column_double(st,2)},
      {"type",reinterpret_cast<const char*>(sqlite3_column_text(st,3))},
      {"category",reinterpret_cast<const char*>(sqlite3_column_text(st,4))},
      {"date",reinterpret_cast<const char*>(sqlite3_column_text(st,5))}});
    sqlite3_finalize(st); return out;
}
json Database::addTransaction(const json& item){
    const std::string description=item.at("description").get<std::string>();
    const double amount=item.at("amount").get<double>();
    const std::string type=item.at("type").get<std::string>();
    const std::string date=item.at("date").get<std::string>();
    std::string category=item.value("category","");
    if(category.empty()) category=ExpenseClassifier::classify(description);
    if(description.empty()||description.size()>180) throw std::invalid_argument("Description must be 1-180 characters");
    if(!std::isfinite(amount)||amount<=0||amount>1000000000.0) throw std::invalid_argument("Amount must be greater than zero");
    if(type!="income"&&type!="expense") throw std::invalid_argument("Type must be income or expense");
    if(date.size()!=10) throw std::invalid_argument("Date must use YYYY-MM-DD");
    std::lock_guard lock(mutex_); sqlite3_stmt* st=nullptr;
    check(sqlite3_prepare_v2(db_,"INSERT INTO transactions(description,amount,type,category,date) VALUES(?,?,?,?,?)",-1,&st,nullptr),db_);
    sqlite3_bind_text(st,1,description.c_str(),-1,SQLITE_TRANSIENT); sqlite3_bind_double(st,2,amount);
    sqlite3_bind_text(st,3,type.c_str(),-1,SQLITE_TRANSIENT); sqlite3_bind_text(st,4,category.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,5,date.c_str(),-1,SQLITE_TRANSIENT); check(sqlite3_step(st),db_);
    int id=(int)sqlite3_last_insert_rowid(db_); sqlite3_finalize(st);
    return {{"id",id},{"description",description},{"amount",amount},{"type",type},{"category",category},{"date",date}};
}
bool Database::deleteTransaction(int id){
    std::lock_guard lock(mutex_); sqlite3_stmt* st=nullptr;
    check(sqlite3_prepare_v2(db_,"DELETE FROM transactions WHERE id=?",-1,&st,nullptr),db_);
    sqlite3_bind_int(st,1,id); check(sqlite3_step(st),db_); bool removed=sqlite3_changes(db_)>0; sqlite3_finalize(st); return removed;
}
json Database::summary(){
    std::lock_guard lock(mutex_); sqlite3_stmt* st=nullptr;
    check(sqlite3_prepare_v2(db_,R"SQL(SELECT
      COALESCE(SUM(CASE WHEN type='income' THEN amount ELSE 0 END),0),
      COALESCE(SUM(CASE WHEN type='expense' THEN amount ELSE 0 END),0),COUNT(*) FROM transactions)SQL",-1,&st,nullptr),db_);
    check(sqlite3_step(st),db_); double income=sqlite3_column_double(st,0), expenses=sqlite3_column_double(st,1);
    int count=sqlite3_column_int(st,2); sqlite3_finalize(st);
    check(sqlite3_prepare_v2(db_,"SELECT category,SUM(amount) FROM transactions WHERE type='expense' GROUP BY category ORDER BY SUM(amount) DESC",-1,&st,nullptr),db_);
    json categories=json::array();
    while(sqlite3_step(st)==SQLITE_ROW) categories.push_back({{"category",reinterpret_cast<const char*>(sqlite3_column_text(st,0))},{"amount",sqlite3_column_double(st,1)}});
    sqlite3_finalize(st);
    return {{"income",income},{"expenses",expenses},{"balance",income-expenses},{"transactionCount",count},{"categories",categories}};
}
