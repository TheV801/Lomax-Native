// Extract the world containers of the European PS1 disc locally.
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#endif
namespace fs = std::filesystem;
struct World { const char* name; unsigned sector, bytes; };
constexpr World worlds[] = {
 {"BONUSXXX",11901,184376},{"EDXXXXXX",11992,551904},{"HAUNTEDX",12262,1753572},
 {"LOGOXXXX",13119,129800},{"MAINXXXX",13183,1003820},{"MAPXXXXX",13674,138712},
 {"MEDIEVAL",13742,1310488},{"TITLEXXX",14382,353848},{"VILLAGEX",14555,851192},
 {"WESTXXXX",14971,959136}
};
using Bytes = std::vector<unsigned char>;
Bytes readFile(std::ifstream& disc, unsigned sector, unsigned size) {
 Bytes data(size);
 for (unsigned off=0; off<size; off+=2048, ++sector) {
  disc.seekg(std::streamoff(sector)*2352+24);
  disc.read(reinterpret_cast<char*>(data.data()+off), std::min(2048u,size-off));
 }
 return data;
}
std::string tag(const Bytes& b, size_t i) {
 return std::string(b.begin()+i,b.begin()+i+4);
}
void validate(const Bytes& b) {
 if(b.size()<16 || tag(b,0)!="WRLD" || tag(b,8)!="PS-X")
  throw std::runtime_error("Cabecera de mundo incorrecta.");
 for(size_t i=0;i<b.size();) {
  if(b.size()-i<8) throw std::runtime_error("Bloque incompleto.");
  size_t len=0;
  for(size_t j=i+4;j<i+8;j++) len=len*256+b[j];
  if(len>b.size()-i-8) throw std::runtime_error("Longitud de bloque incorrecta.");
  i+=8+len;
 }
}
int run(const fs::path& track, const fs::path& dest) {
 std::ifstream disc(track,std::ios::binary);
 disc.exceptions(std::ios::failbit|std::ios::badbit);
 if(fs::file_size(track)!=37514400) throw std::runtime_error("Se requiere el BIN europeo de la pista 01.");
 auto boot=readFile(disc,15628,68);
 if(std::string(boot.begin(),boot.end()).find("sles_004.51;1")==std::string::npos)
  throw std::runtime_error("Identificador de disco incorrecto.");
 auto stage=dest; stage+=".partial";
 if(fs::exists(dest)||!fs::create_directory(stage))
  throw std::runtime_error("El destino ya existe o no se puede crear.");
 try {
  for(const auto& w:worlds) {
   auto b=readFile(disc,w.sector,w.bytes); validate(b);
   std::ofstream out(stage/(std::string(w.name)+".WLD"),std::ios::binary);
   out.exceptions(std::ios::failbit|std::ios::badbit);
   out.write(reinterpret_cast<const char*>(b.data()),b.size());out.close();
  }
  fs::rename(stage,dest);
 } catch(...) {fs::remove_all(stage);throw;}
 std::cout<<"10 mundos importados.\n";return 0;
}
#ifdef _WIN32
int wmain(int argc,wchar_t** argv) {
 try {
  if(argc==3)return run(argv[1],argv[2]);
  wchar_t path[32768]={}; OPENFILENAMEW dlg={};
  dlg.lStructSize=sizeof(dlg);dlg.lpstrFile=path;dlg.nMaxFile=32768;
  dlg.lpstrFilter=L"Pista 01 (*.bin)\0*.bin\0";dlg.lpstrTitle=L"Lomax PAL - selecciona el BIN de la pista 01";
  dlg.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
  if(!GetOpenFileNameW(&dlg))return 1;
  auto dest=fs::path(path).parent_path()/L"Lomax-worlds";
  run(path,dest);MessageBoxW(nullptr,dest.c_str(),L"Mundos importados",MB_OK);return 0;
 } catch(const std::exception& e){MessageBoxA(nullptr,e.what(),"Error de importacion",MB_ICONERROR);return 1;}
}
#else
int main(int argc,char** argv) {
 try {if(argc!=3)return 2;return run(argv[1],argv[2]);}
 catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
#endif
