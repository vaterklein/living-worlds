// SPDX-License-Identifier: GPL-2.0-or-later
#include "policy.h"
#include <cassert>
int main(){
 using namespace lw;
 Box a{0,0,1920,1080},b{-1920,0,0,1080};
 assert(panorama({a,b})&&panorama({b,a}));
 assert(!panorama({a})&&!panorama({a,b,a})&&!panorama({a,{0,1080,1920,2160}}));
 assert(!panorama({a,{-1280,0,0,1080}})&&!panorama({a,{-1920,10,0,1090}}));
 for(int i=0;i<32;i++)assert(pause(i&1,i&2,i&4,i&8,i&16)==(i!=0));
 assert(file(0,false)==L"Laptop_Single.mp4"&&file(1,true)==L"ECO_Dual.mp4"&&file(2,false)==L"HQ_Single.mp4");
}
