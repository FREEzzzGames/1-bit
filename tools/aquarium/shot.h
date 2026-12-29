#pragma once
#include "Render.h"
#include <cassert>
inline void shot(const aq::Pixel&g,const char*name){
 FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n135 240\n255\n");
 for(auto&row:g.pix)for(auto c:row){
  fputc((c>>11)*255/31,f);fputc(((c>>5)&63)*255/63,f);fputc((c&31)*255/31,f);
 }
 fclose(f);
}
