// Run with GLES3 SDL2 and SHIN_GLES: checks native BGRA texture swizzling,
// blending and reusing an unchanged touch texture. No real GPU timing claim.
#include "graphics/gpu/presenter.hpp"
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <array>
#include <cassert>
int main(){SDL_SetMainReady();assert(SDL_Init(SDL_INIT_VIDEO)==0);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);auto*w=SDL_CreateWindow("GLES check",0,0,64,64,SDL_WINDOW_OPENGL);assert(w);auto context=SDL_GL_CreateContext(w);assert(context);{
 shin::GpuPresenter gpu([](const char*n){return SDL_GL_GetProcAddress(n);});
 using Read=void(*)(int,int,int,int,unsigned,unsigned,void*);auto read=reinterpret_cast<Read>(SDL_GL_GetProcAddress("glReadPixels"));
 auto check=[&](int r,int g,int b){unsigned char pixel[4]{};read(32,32,1,1,0x1908,0x1401,pixel);assert(abs(int(pixel[0])-r)<=2&&abs(int(pixel[1])-g)<=2&&abs(int(pixel[2])-b)<=2);};
 std::array<uint32_t,4> red;red.fill(0xffff0000);std::array<uint32_t,4>blue;blue.fill(0xff0000ff);std::array<uint32_t,4>white;white.fill(0x80ffffff);
 for(int mode=0;mode<3;++mode){gpu.draw(red.data(),2,2,64,64,mode);check(255,0,0);gpu.draw(blue.data(),2,2,64,64,mode);check(0,0,255);}
 gpu.draw(red.data(),2,2,64,64,0);gpu.overlay(white.data(),2,2,64,64,true);check(255,128,128);
 gpu.draw(blue.data(),2,2,64,64,0);gpu.overlay(white.data(),2,2,64,64,false);check(128,128,255);
 }SDL_GL_DeleteContext(context);SDL_DestroyWindow(w);SDL_Quit();}
