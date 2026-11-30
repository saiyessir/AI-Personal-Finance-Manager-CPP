#include "database.hpp"
#include "finance_service.hpp"
#include "classifier.hpp"
#include "auth.hpp"
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <cstdlib>
#include <iostream>
#include <unordered_map>
#include <chrono>
#include <mutex>
using nlohmann::json;
static std::string cookieValue(const httplib::Request& req,const std::string& key){
    if(!req.has_header("Cookie"))return "";
    std::string cookies=req.get_header_value("Cookie"),needle=key+"=";size_t p=cookies.find(needle);
    if(p==std::string::npos)return "";p+=needle.size();size_t e=cookies.find(';',p);
    return cookies.substr(p,e==std::string::npos?e:e-p);
}
static bool sameOrigin(const httplib::Request& req){
    if(!req.has_header("Origin"))return true;
    const std::string origin=req.get_header_value("Origin"),host=req.get_header_value("Host");
    return !host.empty()&&(origin=="https://"+host||origin=="http://"+host);
}
int main(){
    const char* dbEnv=std::getenv("FINANCE_DB");const char* portEnv=std::getenv("PORT");
    const char* secureEnv=std::getenv("COOKIE_SECURE");
    const std::string dbPath=dbEnv?dbEnv:"data/finance.db";const int port=portEnv?std::stoi(portEnv):8080;
    const bool secureCookie=secureEnv&&std::string(secureEnv)=="true";
    std::mutex attemptsMutex;std::unordered_map<std::string,std::pair<int,std::chrono::steady_clock::time_point>> attempts;
    auto rateLimited=[&](const std::string& ip){std::lock_guard lock(attemptsMutex);auto now=std::chrono::steady_clock::now();auto& a=attempts[ip];if(now-a.second>std::chrono::minutes(10)){a={0,now};}if(a.first>=10)return true;++a.first;return false;};
    try{
      Database database(dbPath);FinanceService service(database);AuthManager auth(database);httplib::Server server;
      server.set_payload_max_length(1024*1024);
      server.set_default_headers({{"X-Content-Type-Options","nosniff"},{"Referrer-Policy","no-referrer"},{"X-Frame-Options","DENY"},{"Content-Security-Policy","default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self'; base-uri 'none'; form-action 'self'; frame-ancestors 'none'"}});
      auto sendJson=[](httplib::Response& res,const json& value,int status=200){res.status=status;res.set_content(value.dump(2),"application/json; charset=utf-8");};
      auto setCookie=[&](httplib::Response& res,const std::string& token,int age){
        std::string value="finance_session="+token+"; Path=/; HttpOnly; SameSite=Strict; Max-Age="+std::to_string(age);
        if(secureCookie)value+="; Secure";res.set_header("Set-Cookie",value);
      };
      auto userId=[&](const httplib::Request& req)->int{
        auto id=auth.userForToken(cookieValue(req,"finance_session"));return id?*id:0;
      };
      auto requireOrigin=[&](const httplib::Request& req,httplib::Response& res){
        if(!sameOrigin(req)){sendJson(res,{{"error","Cross-origin request rejected"}},403);return false;}return true;
      };
      server.Get("/api/health",[&](const httplib::Request&,httplib::Response& res){sendJson(res,{{"status","ok"},{"service","AI Personal Finance Manager"}});});
      server.Post("/api/auth/register",[&](const httplib::Request& req,httplib::Response& res){
        if(!requireOrigin(req,res))return;
        if(rateLimited(req.remote_addr)){sendJson(res,{{"error","Too many attempts. Try again later."}},429);return;}
        try{auto body=json::parse(req.body);std::string username=body.at("username").get<std::string>(),password=body.at("password").get<std::string>();
          if(!auth.registerUser(username,password)){sendJson(res,{{"error","That username is already taken"}},409);return;}
          auto token=auth.login(username,password);setCookie(res,*token,43200);sendJson(res,{{"authenticated",true}},201);
        }catch(const std::invalid_argument& e){sendJson(res,{{"error",e.what()}},400);}
         catch(const std::exception& e){sendJson(res,{{"error","Invalid registration request"}},400);}
      });
      server.Post("/api/auth/login",[&](const httplib::Request& req,httplib::Response& res){
        if(!requireOrigin(req,res))return;
        if(rateLimited(req.remote_addr)){sendJson(res,{{"error","Too many attempts. Try again later."}},429);return;}
        try{auto body=json::parse(req.body);auto token=auth.login(body.at("username").get<std::string>(),body.at("password").get<std::string>());
          if(!token){sendJson(res,{{"error","Invalid username or password"}},401);return;}
          setCookie(res,*token,43200);sendJson(res,{{"authenticated",true}});
        }catch(...){sendJson(res,{{"error","Invalid username or password"}},401);}
      });
      server.Post("/api/auth/logout",[&](const httplib::Request& req,httplib::Response& res){
        if(!requireOrigin(req,res))return;auth.logout(cookieValue(req,"finance_session"));setCookie(res,"",0);sendJson(res,{{"authenticated",false}});
      });
      server.Get("/api/auth/me",[&](const httplib::Request& req,httplib::Response& res){
        int id=userId(req);if(!id){sendJson(res,{{"authenticated",false}},401);return;}sendJson(res,{{"authenticated",true}});
      });
      server.Get("/api/transactions",[&](const httplib::Request& req,httplib::Response& res){int id=userId(req);if(!id){sendJson(res,{{"error","Authentication required"}},401);return;}sendJson(res,service.transactions(id));});
      server.Post("/api/transactions",[&](const httplib::Request& req,httplib::Response& res){
        if(!requireOrigin(req,res))return;int id=userId(req);if(!id){sendJson(res,{{"error","Authentication required"}},401);return;}
        try{sendJson(res,service.create(id,json::parse(req.body)),201);}catch(const std::exception& e){sendJson(res,{{"error",e.what()}},400);}
      });
      server.Delete(R"(/api/transactions/(\d+))",[&](const httplib::Request& req,httplib::Response& res){
        if(!requireOrigin(req,res))return;int uid=userId(req);if(!uid){sendJson(res,{{"error","Authentication required"}},401);return;}
        int id=std::stoi(req.matches[1]);if(service.remove(uid,id))sendJson(res,{{"deleted",true}});else sendJson(res,{{"error","Transaction not found"}},404);
      });
      server.Get("/api/summary",[&](const httplib::Request& req,httplib::Response& res){int id=userId(req);if(!id){sendJson(res,{{"error","Authentication required"}},401);return;}sendJson(res,database.summary(id));});
      server.Get("/api/insights",[&](const httplib::Request& req,httplib::Response& res){int id=userId(req);if(!id){sendJson(res,{{"error","Authentication required"}},401);return;}sendJson(res,service.insights(id));});
      server.Get("/api/classify",[&](const httplib::Request& req,httplib::Response& res){
        if(!userId(req)){sendJson(res,{{"error","Authentication required"}},401);return;}
        if(!req.has_param("description")){sendJson(res,{{"error","description query parameter required"}},400);return;}
        sendJson(res,{{"category",ExpenseClassifier::classify(req.get_param_value("description"))}});
      });
      server.set_mount_point("/",FINANCE_WEB_DIR);
      std::cout<<"Finance Manager running on port "<<port<<"\n";
      if(!server.listen("0.0.0.0",port)){std::cerr<<"Could not start server on port "<<port<<"\n";return 1;}
    }catch(const std::exception& e){std::cerr<<"Startup error: "<<e.what()<<"\n";return 1;}
    return 0;
}
