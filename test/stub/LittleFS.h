#pragma once
#include "Arduino.h"
#include <filesystem>
#include <memory>
#include <vector>
namespace sf=std::filesystem;
struct File{ std::shared_ptr<FILE> h; std::string nome; std::shared_ptr<std::vector<std::string>> dir; size_t di=0; bool ok=false;
 explicit operator bool()const{return ok;}
 size_t size(){long p=ftell(h.get());fseek(h.get(),0,SEEK_END);long e=ftell(h.get());fseek(h.get(),p,SEEK_SET);return e;}
 bool seek(size_t p){return !fseek(h.get(),(long)p,SEEK_SET);}
 size_t read(uint8_t*b,size_t n){return fread(b,1,n,h.get());}
 size_t write(const uint8_t*b,size_t n){return fwrite(b,1,n,h.get());}
 size_t write(uint8_t b){return write(&b,1);}
 void close(){h.reset();ok=false;}
 const char*name(){return nome.c_str();}
 File openNextFile(){File f;if(dir&&di<dir->size()){f.nome=(*dir)[di++];f.ok=true;}return f;} };
struct FS_{ size_t totale=1966080;
 std::string P(const std::string&s){return "fs"+s;}
 bool begin(bool){sf::create_directories("fs");return true;}
 bool exists(const std::string&p){return sf::exists(P(p));}
 bool mkdir(const std::string&p){return sf::create_directory(P(p));}
 bool remove(const std::string&p){return sf::remove(P(p));}
 bool rename(const std::string&a,const std::string&b){sf::rename(P(a),P(b));return true;}
 size_t totalBytes(){return totale;}
 size_t usedBytes(){size_t n=0;for(auto&e:sf::recursive_directory_iterator("fs"))if(e.is_regular_file())n+=(e.file_size()+4095)/4096*4096;return n;}
 File open(const std::string&p,const char*m="r"){File f;f.nome=p;if(sf::is_directory(P(p))){f.dir=std::make_shared<std::vector<std::string>>();for(auto&e:sf::directory_iterator(P(p)))f.dir->push_back(e.path().filename().string());f.ok=true;return f;}
  std::string mm=std::string(m)+"b";if(mm=="ab")mm="a+b";FILE*h=fopen(P(p).c_str(),mm.c_str());if(h){f.h=std::shared_ptr<FILE>(h,fclose);f.ok=true;}return f;}
};
inline FS_ LittleFS;
