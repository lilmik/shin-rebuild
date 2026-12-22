#pragma once
#include "shader_source.hpp"
#ifdef SHIN_MOBILE
#include "touch_glass.hpp"
#endif
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define SHIN_GL_CALL __stdcall
#else
#define SHIN_GL_CALL
#endif
namespace shin {
// GPU-only scaling. The CPU uploads the original framebuffer; no CPU upscaled image.
class GpuPresenter {
#define GPU_FUNCTIONS(F) \
 F(unsigned,CreateShader,(unsigned)) F(void,ShaderSource,(unsigned,int,const char*const*,const int*)) F(void,CompileShader,(unsigned)) F(void,GetShaderiv,(unsigned,unsigned,int*)) F(void,GetShaderInfoLog,(unsigned,int,int*,char*)) F(unsigned,CreateProgram,()) F(void,AttachShader,(unsigned,unsigned)) F(void,BindAttribLocation,(unsigned,unsigned,const char*)) F(void,LinkProgram,(unsigned)) F(void,GetProgramiv,(unsigned,unsigned,int*)) F(void,GetProgramInfoLog,(unsigned,int,int*,char*)) F(void,DeleteShader,(unsigned)) F(void,DeleteProgram,(unsigned)) F(void,UseProgram,(unsigned)) F(int,GetUniformLocation,(unsigned,const char*)) F(void,Uniform1i,(int,int)) F(void,Uniform2f,(int,float,float)) F(void,GenBuffers,(int,unsigned*)) F(void,BindBuffer,(unsigned,unsigned)) F(void,BufferData,(unsigned,std::ptrdiff_t,const void*,unsigned)) F(void,DeleteBuffers,(int,const unsigned*)) F(void,GenVertexArrays,(int,unsigned*)) F(void,BindVertexArray,(unsigned)) F(void,DeleteVertexArrays,(int,const unsigned*)) F(void,EnableVertexAttribArray,(unsigned)) F(void,VertexAttribPointer,(unsigned,int,unsigned,unsigned char,int,const void*)) F(void,GenTextures,(int,unsigned*)) F(void,DeleteTextures,(int,const unsigned*)) F(void,BindTexture,(unsigned,unsigned)) F(void,TexParameteri,(unsigned,unsigned,int)) F(void,TexImage2D,(unsigned,int,int,int,int,int,unsigned,unsigned,const void*)) F(void,TexSubImage2D,(unsigned,int,int,int,int,int,unsigned,unsigned,const void*)) F(void,PixelStorei,(unsigned,int)) F(void,Viewport,(int,int,int,int)) F(void,ClearColor,(float,float,float,float)) F(void,Clear,(unsigned)) F(void,DrawArrays,(unsigned,int,int)) F(void,ReadPixels,(int,int,int,int,unsigned,unsigned,void*)) F(void,Enable,(unsigned)) F(void,Disable,(unsigned)) F(void,BlendFunc,(unsigned,unsigned)) F(void,ActiveTexture,(unsigned)) F(const unsigned char*,GetString,(unsigned))
#define DECL(ret,name,args) using name##Fn=ret(SHIN_GL_CALL*)args;name##Fn name=nullptr;
 GPU_FUNCTIONS(DECL)
#undef DECL
 bool overlay_=false;unsigned overlay_texture_=0;int overlay_w_=0,overlay_h_=0;
#ifdef SHIN_MOBILE
 unsigned glass_=0;
 int scene_w_=1,scene_h_=1;
#endif
 unsigned programs_[2]{},texture_=0,label_texture_=0,buffer_=0,vao_=0;int lw_=0,lh_=0;int tw_=0,th_=0;std::string renderer_;
 unsigned compile(unsigned type,const char*source){std::string adapted(source);
#if defined(SHIN_GLES)
 if(adapted.rfind("#version 130",0)==0)adapted.replace(0,12,"#version 300 es\nprecision highp float;\nprecision highp int;");
#elif defined(__APPLE__)
 if(adapted.rfind("#version 130",0)==0)adapted.replace(0,12,"#version 150");
#endif
 source=adapted.c_str();unsigned shader=CreateShader(type);ShaderSource(shader,1,&source,nullptr);CompileShader(shader);int ok=0;GetShaderiv(shader,0x8b81,&ok);if(!ok){char log[4096]{};GetShaderInfoLog(shader,sizeof(log),nullptr,log);DeleteShader(shader);throw std::runtime_error(std::string("GPU shader: ")+log);}return shader;}
 unsigned link(const char*fragment){const char*vertex="#version 130\nin vec2 Position;in vec2 UV;out vec4 TEX0;void main(){gl_Position=vec4(Position,0,1);TEX0=vec4(UV,0,1);}";unsigned vs=compile(0x8b31,vertex),fs=compile(0x8b30,fragment),program=CreateProgram();AttachShader(program,vs);AttachShader(program,fs);BindAttribLocation(program,0,"Position");BindAttribLocation(program,1,"UV");LinkProgram(program);DeleteShader(vs);DeleteShader(fs);int ok=0;GetProgramiv(program,0x8b82,&ok);if(!ok){char log[4096]{};GetProgramInfoLog(program,sizeof(log),nullptr,log);DeleteProgram(program);throw std::runtime_error(std::string("GPU link: ")+log);}return program;}
 void image(const uint32_t*p,int iw,int ih,int x,int y,int ow,int oh,int mode,bool update=true,bool alpha=false){
  ActiveTexture(0x84c0);BindTexture(0xde1,texture_);PixelStorei(0xcf5,4);TexParameteri(0xde1,0x2801,mode==1?0x2601:0x2600);TexParameteri(0xde1,0x2800,mode==1?0x2601:0x2600);TexParameteri(0xde1,0x2802,0x812f);TexParameteri(0xde1,0x2803,0x812f);
#ifdef SHIN_GLES
  // Upload native BGRA bytes without a CPU channel-conversion pass.
  // GLES3 texture swizzling applies the R/B correction in texture sampling.
  TexParameteri(0xde1,0x8e42,0x1905);TexParameteri(0xde1,0x8e44,0x1903);
  constexpr unsigned upload_format=0x1908;
#else
  constexpr unsigned upload_format=0x80e1;
#endif
  if(tw_!=iw||th_!=ih){TexImage2D(0xde1,0,0x8058,iw,ih,0,upload_format,0x1401,p);tw_=iw;th_=ih;}else if(update)TexSubImage2D(0xde1,0,0,0,iw,ih,upload_format,0x1401,p);
  unsigned program=programs_[mode==2?1:0];
#ifdef SHIN_MOBILE
  if(overlay_)program=glass_;
#endif
  UseProgram(program);Uniform1i(GetUniformLocation(program,"Alpha"),(alpha||overlay_)?1:0);Uniform1i(GetUniformLocation(program,"Texture"),0);Uniform2f(GetUniformLocation(program,"TextureSize"),float(iw),float(ih));Uniform2f(GetUniformLocation(program,"OutputSize"),float(ow),float(oh));Viewport(x,y,ow,oh);BindVertexArray(vao_);DrawArrays(5,0,4);
 }
public:
 template<class Resolver>explicit GpuPresenter(Resolver resolve){
#define LOAD(ret,name,args) name=reinterpret_cast<name##Fn>(resolve("gl" #name));if(!name)throw std::runtime_error("GPU missing gl" #name);
 GPU_FUNCTIONS(LOAD)
#undef LOAD
  auto*name=GetString(0x1f01);renderer_=name?reinterpret_cast<const char*>(name):"Unknown";
  if(!std::getenv("SHIN_ALLOW_SOFTWARE_GPU")&&(renderer_.find("llvmpipe")!=std::string::npos||renderer_.find("Software Rasterizer")!=std::string::npos||renderer_.find("GDI Generic")!=std::string::npos))throw std::runtime_error("Hardware GPU unavailable: "+renderer_);
  programs_[0]=link("#version 130\nuniform sampler2D Texture;uniform int Alpha;in vec4 TEX0;out vec4 FragColor;void main(){vec4 c=texture(Texture,TEX0.xy);FragColor=vec4(c.rgb,Alpha==1?c.a:1.0);}");programs_[1]=link(xbrz_fragment);
#ifdef SHIN_MOBILE
  glass_=link(touch_glass_fragment);
#endif
  const float vertices[]={-1,1,0,0,-1,-1,0,1,1,1,1,0,1,-1,1,1};GenVertexArrays(1,&vao_);BindVertexArray(vao_);GenBuffers(1,&buffer_);BindBuffer(0x8892,buffer_);BufferData(0x8892,sizeof(vertices),vertices,0x88e4);EnableVertexAttribArray(0);VertexAttribPointer(0,2,0x1406,0,4*sizeof(float),nullptr);EnableVertexAttribArray(1);VertexAttribPointer(1,2,0x1406,0,4*sizeof(float),reinterpret_cast<void*>(2*sizeof(float)));GenTextures(1,&texture_);
 }
 ~GpuPresenter(){
#ifdef SHIN_MOBILE
  if(glass_)DeleteProgram(glass_);
#endif
  if(overlay_texture_)DeleteTextures(1,&overlay_texture_);if(label_texture_)DeleteTextures(1,&label_texture_);if(texture_)DeleteTextures(1,&texture_);if(buffer_)DeleteBuffers(1,&buffer_);if(vao_)DeleteVertexArrays(1,&vao_);for(auto p:programs_)if(p)DeleteProgram(p);}
#ifdef SHIN_MOBILE
 void set_rocker(float x,float y,float sx,float sy,float dx,float dy){
  UseProgram(glass_);
  Uniform2f(GetUniformLocation(glass_,"PadCenter"),x,y);
  Uniform2f(GetUniformLocation(glass_,"PadScale"),sx,sy);
  Uniform2f(GetUniformLocation(glass_,"PadTilt"),dx,dy);
 }
 // GLES 3 and desktop GL both support GL_UNPACK_ROW_LENGTH. Restore it
 // before uploading the next game frame, whose rows use a different stride.
 void update_overlay_region(const uint32_t* pixels,int stride,int x,int y,int w,int h){
  ActiveTexture(0x84c0);
  BindTexture(0xde1,overlay_texture_);
  PixelStorei(0x0cf2,stride);
#ifdef SHIN_GLES
  constexpr unsigned format=0x1908;
#else
  constexpr unsigned format=0x80e1;
#endif
  TexSubImage2D(0xde1,0,x,y,w,h,format,0x1401,pixels+size_t(y)*stride+x);
  PixelStorei(0x0cf2,0);
 }
#endif
 void overlay(const uint32_t*p,int iw,int ih,int w,int h,bool update=true){unsigned saved=texture_;int sw=tw_,sh=th_;
#ifdef SHIN_MOBILE
  // Reuse the frame already uploaded by draw(). The next draw resets filtering.
  ActiveTexture(0x84c1);
  BindTexture(0xde1,saved);
  TexParameteri(0xde1,0x2801,0x2601);
  TexParameteri(0xde1,0x2800,0x2601);
  UseProgram(glass_);
  Uniform1i(GetUniformLocation(glass_,"Scene"),1);
  Uniform2f(GetUniformLocation(glass_,"SceneScale"),float(w)/scene_w_,float(h)/scene_h_);
#endif
  if(!overlay_texture_)GenTextures(1,&overlay_texture_);texture_=overlay_texture_;tw_=overlay_w_;th_=overlay_h_;overlay_=true;Enable(0xbe2);BlendFunc(0x302,0x303);image(p,iw,ih,0,0,w,h,1,update);Disable(0xbe2);overlay_=false;overlay_w_=tw_;overlay_h_=th_;texture_=saved;tw_=sw;th_=sh;}
 // Use the plain alpha shader, independent of the game filter and the
 // mobile control shader. The filter notice is hidden while the dialog
 // is open, so both can share one texture.
 void panel(const uint32_t* pixels,int iw,int ih,int w,int h,int ow,int oh,bool upload){
  if(!pixels||iw<=0||ih<=0||ow<=0||oh<=0)return;
  if(!label_texture_)GenTextures(1,&label_texture_);
  std::swap(texture_,label_texture_);
  std::swap(tw_,lw_);std::swap(th_,lh_);
  Enable(0xbe2);BlendFunc(0x302,0x303);
  image(pixels,iw,ih,(w-ow)/2,(h-oh)/2,ow,oh,iw==ow&&ih==oh?0:1,upload,true);
  Disable(0xbe2);
  std::swap(texture_,label_texture_);
  std::swap(tw_,lw_);std::swap(th_,lh_);
 }
 void capture(const char*path,int w,int h){std::vector<unsigned char>data(size_t(w)*h*3);PixelStorei(0xd05,1);ReadPixels(0,0,w,h,0x1907,0x1401,data.data());std::ofstream out(path,std::ios::binary);out<<"P6\n"<<w<<" "<<h<<"\n255\n";for(int y=h-1;y>=0;--y)out.write(reinterpret_cast<const char*>(data.data()+size_t(y)*w*3),w*3);}
 const std::string& renderer()const{return renderer_;}
 void draw(const uint32_t*p,int iw,int ih,int width,int height,int mode,const char*notice=nullptr,int offset_x=0,bool upload=true){if(iw<=0||ih<=0||width<=0||height<=0)return;ClearColor(0,0,0,1);Clear(0x4000);
#ifdef SHIN_HARMONY
  // The logical canvas already matches this surface, rounded to whole pixels.
  int ow=width,oh=height;
#else
  double scale=std::min(double(width)/iw,double(height)/ih);int ow=int(iw*scale),oh=int(ih*scale);
#endif
#ifdef SHIN_MOBILE
  scene_w_=std::max(1,ow);scene_h_=std::max(1,oh);
#endif
  image(p,iw,ih,offset_x+(width-ow)/2,(height-oh)/2,ow,oh,(iw==ow&&ih==oh)?0:mode,upload);
  if(notice){const char*keys="NEARSTBILXZ123/GPU";const unsigned char glyph[][5]={{127,4,8,16,127},{127,73,73,73,65},{126,17,17,17,126},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{127,73,73,73,54},{0,65,127,65,0},{127,64,64,64,64},{99,20,8,20,99},{97,81,73,69,67},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{32,16,8,4,2},{62,65,73,73,122},{127,9,9,9,6},{63,64,64,64,63}};int w=int(std::strlen(notice))*12+12,h=26;std::vector<uint32_t>text(size_t(w)*h,0);for(int i=0;notice[i];++i)if(auto*found=std::strchr(keys,notice[i]))for(int x=0;x<5;++x)for(int y=0;y<7;++y)if(glyph[found-keys][x]&(1<<y))for(int a=0;a<2;++a)for(int b=0;b<2;++b)text[size_t(6+y*2+b)*w+6+i*12+x*2+a]=0xffffff;unsigned original=texture_;int owcache=tw_,ohcache=th_;if(!label_texture_)GenTextures(1,&label_texture_);texture_=label_texture_;tw_=lw_;th_=lh_;image(text.data(),w,h,8,height-8-h,w,h,0);lw_=tw_;lh_=th_;texture_=original;tw_=owcache;th_=ohcache;}
 }
};
#undef GPU_FUNCTIONS
}
#undef SHIN_GL_CALL
