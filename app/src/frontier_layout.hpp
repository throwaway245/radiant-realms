#pragma once

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace radiant::frontier {
using Point = std::pair<double,double>;
using Stroke = std::vector<Point>;
inline const Stroke river{{-13.9,-20},{-9.4,-11},{-9.1,-7.3},{-10.4,-4.7},{-11.35,-1.32},{-10.8,1.23},{-8.9,3.48},{-6.45,4.65},{-3.55,5.15},{-.8,5.0},{2.2,5.32},{5.0,5.14},{7.7,4.36},{10.35,3.24},{13.65,2.6},{16.8,2.8},{23,5.96}};
inline const std::vector<Stroke> roads{
  {{-9.1,.75},{-6.7,.98},{-4.8,.6},{-2.4,1.13},{-.65,1.77},{1.2,1.63},{3.15,.92},{5.3,1.05},{8.05,.75},{9.8,-.4},{11.22,-2.1},{14.5,-3.2},{19,-4}},
  {{-2.8,1},{-4.15,1.95},{-4.92,3.86}},
  {{3.1,1},{4.55,1.9},{6,3.25},{6,6.63},{7.8,8.15},{11,9.2},{15.1,9.5}},
  {{2.7,1.2},{2.89,-.9},{3.32,-2.9},{3.58,-6.45},{4.45,-9.5},{7,-13.5}},
  {{-4,.55},{-4.08,-2.7},{-5.15,-4.55},{-6.33,-6.1},{-6.73,-8.5}},
  {{-.08,1.5},{.1,-.95}}
};
inline double segmentDistanceSquared(double x,double y,const Stroke& path){double best=1e30;for(size_t i=1;i<path.size();++i){const auto [ax,ay]=path[i-1];const auto [bx,by]=path[i];const double dx=bx-ax,dy=by-ay,den=dx*dx+dy*dy;const double t=den?std::clamp(((x-ax)*dx+(y-ay)*dy)/den,0.0,1.0):0;const double ox=x-ax-dx*t,oy=y-ay-dy*t;best=std::min(best,ox*ox+oy*oy);}return best;}
inline double riverDistance(double x,double y){return std::sqrt(segmentDistanceSquared(x,y,river))-(1.51+std::sin(x*.48+y*.18)*.17);}
inline double roadDistance(double x,double y){double best=1e30;for(const auto&route:roads)best=std::min(best,segmentDistanceSquared(x,y,route));const double plaza=std::hypot(x/2.27,(y+.23)/1.66)-1;return std::min(std::sqrt(best)-.32,plaza);}
inline bool bridge(double x,double y){return std::abs(x-6)<=.64&&y>3.15&&y<6.8;}
inline double plazaDistance(double x,double y){return std::hypot(x/2.12,(y+.23)/1.52)-1;}
} // namespace radiant::frontier
