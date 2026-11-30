#include "auth.hpp"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#include <array>
#include <regex>
#include <stdexcept>
static std::string hex(const unsigned char* data,size_t n){
    static const char* d="0123456789abcdef"; std::string out; out.reserve(n*2);
    for(size_t i=0;i<n;i++){out.push_back(d[data[i]>>4]);out.push_back(d[data[i]&15]);} return out;
}
static bool unhex(const std::string& s,unsigned char* out,size_t n){
    if(s.size()!=n*2)return false;
    auto v=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};
    for(size_t i=0;i<n;i++){int a=v(s[i*2]),b=v(s[i*2+1]);if(a<0||b<0)return false;out[i]=(a<<4)|b;}return true;
}
static std::string derive(const std::string& password,const std::string& salt){
    std::array<unsigned char,32> out{};
    if(PKCS5_PBKDF2_HMAC(password.c_str(),(int)password.size(),
       reinterpret_cast<const unsigned char*>(salt.data()),(int)salt.size(),
       310000,EVP_sha256(),(int)out.size(),out.data())!=1) throw std::runtime_error("Password hashing failed");
    return hex(out.data(),out.size());
}
bool AuthManager::registerUser(const std::string& username,const std::string& password){
    static const std::regex valid("^[A-Za-z0-9_.-]{3,32}$");
    if(!std::regex_match(username,valid)) throw std::invalid_argument("Username must be 3-32 characters: letters, numbers, dot, underscore or hyphen");
    if(password.size()<12||password.size()>128) throw std::invalid_argument("Password must be 12-128 characters");
    std::array<unsigned char,16> salt{};
    if(RAND_bytes(salt.data(),(int)salt.size())!=1) throw std::runtime_error("Secure random generation failed");
    return db_.createUser(username,hex(salt.data(),salt.size()),derive(password,std::string(reinterpret_cast<char*>(salt.data()),salt.size())));
}
std::optional<std::string> AuthManager::login(const std::string& username,const std::string& password){
    auto record=db_.userCredentials(username); if(!record)return std::nullopt;
    std::array<unsigned char,32> expected{},actual{};
    if(!unhex(record->at("hash").get<std::string>(),expected.data(),expected.size()))return std::nullopt;
    std::string salt=record->at("salt").get<std::string>();
    std::string candidate=derive(password,salt);
    if(!unhex(candidate,actual.data(),actual.size())||CRYPTO_memcmp(expected.data(),actual.data(),actual.size())!=0)return std::nullopt;
    std::array<unsigned char,32> token{};
    if(RAND_bytes(token.data(),(int)token.size())!=1)throw std::runtime_error("Secure random generation failed");
    std::string value=hex(token.data(),token.size());
    std::lock_guard lock(mutex_);
    sessions_[value]={record->at("id").get<int>(),std::chrono::steady_clock::now()+std::chrono::hours(12)};
    return value;
}
std::optional<int> AuthManager::userForToken(const std::string& token){
    std::lock_guard lock(mutex_); auto it=sessions_.find(token);
    if(it==sessions_.end())return std::nullopt;
    if(it->second.expires<std::chrono::steady_clock::now()){sessions_.erase(it);return std::nullopt;}
    return it->second.userId;
}
void AuthManager::logout(const std::string& token){std::lock_guard lock(mutex_);sessions_.erase(token);}
