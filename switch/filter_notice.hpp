#pragma once
#include <SDL.h>
#include <cstring>
inline void draw_filter_notice(SDL_Renderer*r,int mode){
 const char*text=mode==0?"1/3 NEAREST":mode==1?"2/3 BILINEAR":"3/3 XBRZ";
 const char*keys="NEARSTBILXZ123/";const unsigned char glyph[][5]={{127,4,8,16,127},{127,73,73,73,65},{126,17,17,17,126},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{127,73,73,73,54},{0,65,127,65,0},{127,64,64,64,64},{99,20,8,20,99},{97,81,73,69,67},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{32,16,8,4,2}};
 SDL_Rect bg{8,8,int(std::strlen(text))*12+12,26};SDL_SetRenderDrawColor(r,0,0,0,255);SDL_RenderFillRect(r,&bg);SDL_SetRenderDrawColor(r,255,255,255,255);
 for(int i=0;text[i];++i){auto*p=std::strchr(keys,text[i]);if(!p)continue;int n=int(p-keys);for(int x=0;x<5;++x)for(int y=0;y<7;++y)if(glyph[n][x]&(1<<y)){SDL_Rect pixel{14+i*12+x*2,14+y*2,2,2};SDL_RenderFillRect(r,&pixel);}}
}
