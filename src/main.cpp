#include "database.hpp"
#include "finance_service.hpp"
#include "classifier.hpp"
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <cstdlib>
#include <iostream>
using nlohmann::json;
int main(){
    const char* dbEnv=std::getenv("FINANCE_DB"); const char* portEnv=std::getenv("PORT");
    const std::string dbPath=dbEnv?dbEnv:"data/finance.db"; const int port=portEnv?std::stoi(portEnv):8080;
    try {
      Database database(dbPath); FinanceService service(database); httplib::Server server;
      auto sendJson=[](httplib::Response& res,const json& value,int status=200){res.status=status;res.set_content(value.dump(2),"application/json; charset=utf-8");};
      server.set_default_headers({{"Access-Control-Allow-Origin","*"},{"Access-Control-Allow-Headers","Content-Type"},{"Access-Control-Allow-Methods","GET, POST, DELETE, OPTIONS"}});
      server.Options(R"(.*)",[](const httplib::Request&,httplib::Response& res){res.status=204;});
      server.Get("/api/health",[&](const httplib::Request&,httplib::Response& res){sendJson(res,{{"status","ok"},{"service","AI Personal Finance Manager"}});});
      server.Get("/api/transactions",[&](const httplib::Request&,httplib::Response& res){sendJson(res,service.transactions());});
      server.Post("/api/transactions",[&](const httplib::Request& req,httplib::Response& res){
        try{auto item=json::parse(req.body);sendJson(res,service.create(item),201);}
        catch(const std::exception& e){sendJson(res,{{"error",e.what()}},400);}
      });
      server.Delete(R"(/api/transactions/(\d+))",[&](const httplib::Request& req,httplib::Response& res){
        int id=std::stoi(req.matches[1]); if(service.remove(id))sendJson(res,{{"deleted",true}});
        else sendJson(res,{{"error","Transaction not found"}},404);
      });
      server.Get("/api/summary",[&](const httplib::Request&,httplib::Response& res){sendJson(res,database.summary());});
      server.Get("/api/insights",[&](const httplib::Request&,httplib::Response& res){sendJson(res,service.insights());});
      server.Get("/api/classify",[&](const httplib::Request& req,httplib::Response& res){
        if(!req.has_param("description")){sendJson(res,{{"error","description query parameter required"}},400);return;}
        sendJson(res,{{"category",ExpenseClassifier::classify(req.get_param_value("description"))}});
      });
      server.set_mount_point("/",FINANCE_WEB_DIR);
      std::cout<<"Finance Manager running at http://localhost:"<<port<<"\n";
      if(!server.listen("0.0.0.0",port)){std::cerr<<"Could not start server on port "<<port<<"\n";return 1;}
    }catch(const std::exception& e){std::cerr<<"Startup error: "<<e.what()<<"\n";return 1;}
    return 0;
}
