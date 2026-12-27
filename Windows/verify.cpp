// SPDX-License-Identifier: GPL-2.0-or-later
#include "import.h"
#include <iostream>
int main(int argc,char**argv){
 if(argc<3)return 1;
 for(int i=2;i<argc;i++)try{std::cout<<lw::install(argv[i],argv[1])<<" OK\n";}catch(...){std::cerr<<"Rejected "<<argv[i]<<"\n";return 2;}
}
