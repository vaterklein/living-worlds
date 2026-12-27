// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstring>
#ifdef _WIN32
#include <bcrypt.h>
#else
#include <openssl/sha.h>
#endif
namespace lw {
namespace fs=std::filesystem;
#include "catalog.h"
inline std::string digest(const std::vector<unsigned char>& b){
 unsigned char h[32]={};
#ifdef _WIN32
 BCRYPT_ALG_HANDLE alg=nullptr;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)throw 1;
 auto rc=BCryptHash(alg,nullptr,0,const_cast<PUCHAR>(b.data()),(ULONG)b.size(),h,sizeof(h));
 BCryptCloseAlgorithmProvider(alg,0);if(rc<0)throw 1;
#else
 SHA256(b.data(),b.size(),h);
#endif
 std::string s;for(auto u:h){const char* hx="0123456789abcdef";s+=hx[u>>4];s+=hx[u&15];}return s;
}
inline fs::path install(fs::path p,const fs::path& root){
 if(!fs::is_regular_file(p)||fs::file_size(p)>54000000)throw 1;
 std::ifstream in(p,std::ios::binary);unsigned char magic[9];
 if(!in.read((char*)magic,9)||memcmp(magic,"LWORLD02",8)||magic[8]<1||magic[8]>sizeof(packs)/sizeof(*packs))throw 1;
 auto& c=packs[magic[8]-1];size_t n=9;for(auto sz:c.sizes)n+=sz;
 auto first=fs::file_size(p);if(first>n||(first!=n&&first!=18000000))throw 1;
 std::vector<unsigned char> b(n);memcpy(b.data(),magic,9);
 if(!in.read((char*)b.data()+9,first-9))throw 1;
 for(size_t off=first;off<n;){
  p.replace_extension(off==18000000?".lwdata":".lwmore");
  size_t need=std::min<size_t>(18000000,n-off);
  if(!fs::is_regular_file(p)||fs::is_symlink(p)||fs::file_size(p)!=need)throw 2;
  std::ifstream side(p,std::ios::binary);if(!side.read((char*)b.data()+off,need))throw 2;
  off+=need;
 }
 if(digest(b)!=c.sha)throw 1;
 fs::create_directories(root);
 auto dst=root/c.folder;
 if(fs::exists(dst)){
  if(fs::is_symlink(dst))throw 3;
  size_t off=9;
  for(int i=0;i<7;i++){
   auto f=dst/files[i];auto len=c.sizes[i];
   if(fs::is_symlink(f)||fs::file_size(f)!=len)throw 3;
   std::vector<unsigned char> x(len);std::ifstream check(f,std::ios::binary);
   if(!check.read((char*)x.data(),len)||memcmp(x.data(),b.data()+off,len))throw 3;
   off+=len;
  }
  return dst;
 }
 auto staging=root/("."+std::string(c.folder)+".partial");
 if(!fs::create_directory(staging))throw 3;
 try{
  size_t off=9;
  for(int i=0;i<7;i++){
   std::ofstream out(staging/files[i],std::ios::binary);
   out.write((char*)b.data()+off,c.sizes[i]);out.close();if(!out)throw 3;off+=c.sizes[i];
  }
  fs::rename(staging,dst);
 }catch(...){fs::remove_all(staging);throw;}
 return dst;
}
}
