// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <vector>
#include <algorithm>
namespace lw {
struct Box {int x,y,r,b;};
inline bool panorama(std::vector<Box> screens) {
 if(screens.size()!=2)return false;
 auto a=screens[0],b=screens[1];
 if(a.x>b.x)std::swap(a,b);
 return a.r==b.x && a.y==b.y && a.b==b.b && a.r-a.x==b.r-b.x && a.r-a.x>a.b-a.y;
}
inline std::wstring file(int quality,bool dual) {
 return std::wstring(quality==0?L"Laptop":quality==1?L"ECO":L"HQ")+(dual?L"_Dual.mp4":L"_Single.mp4");
}
inline bool pause(bool manual,bool battery,bool locked,bool displayOff,bool allCovered){
 return manual||battery||locked||displayOff||allCovered;
}
}
