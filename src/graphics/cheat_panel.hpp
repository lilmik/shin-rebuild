#pragma once
#include "indexed_surface.hpp"
#include "cheat_labels.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace shin {
struct CheatPanel {
    static constexpr int width=528,height=446,first=78,pitch=61;
    static constexpr std::array<int,4> values={5,20,50,100};
    // SDL presents the panel in a separate texture. Other hosts draw directly
    // into their game-sized surface using the same coordinates and artwork.
    struct Layer {
        int width=0,height=0;
        std::vector<uint32_t> pixels;
    };
    int selected=0,interval=100,added=0;
    bool in_level=false,special=false,forms=false,weapons=false,confirm=false,unlocked=false,failed=false;

    int hit(float x,float y,int w,int h,int& choice) const {
        x-=(w-width)/2;
        y-=(h-height)/2;
        if(x<0 || x>=width || y<0 || y>=height)return -1;
        if(y<first)return x>=width-78?5:-1;
        if(y>=first+5*pitch)return x>=395?5:-1;
        const int row=int(y-first)/pitch;
        if(row==1 && x>=242)choice=std::min(3,int(x-242)/66);
        return row;
    }
    void render(IndexedSurface& out,const IndexedSurface& frame,const std::array<uint32_t,256>& palette,
                Layer* layer=nullptr,float scale=1.f) const {
        using namespace cheat_text;
        using Color=uint32_t;
        if(frame.width<width+12 || frame.height<height+12){
            out=frame;
            if(layer)*layer=Layer{};
            return;
        }
        // Keep the texture under 2048px on GLES devices and only allocate
        // pixels for the dialog, even on very wide screens.
        scale=layer?std::clamp(scale,.5f,3.5f):1.f;
        auto px=[scale](int x){return int(x*scale+.5f);};
        if(layer){
            layer->width=px(width);
            layer->height=px(height);
            layer->pixels.assign(size_t(layer->width)*layer->height,0);
        }
        out.width=frame.width;
        out.height=frame.height;
        out.pixels=frame.pixels;
        out.border_rgb.resize(out.pixels.size());
        for(size_t i=0;i<out.pixels.size();++i){
            Color c=!frame.border_rgb.empty()&&frame.border_rgb[i]?frame.border_rgb[i]:palette[out.pixels[i]];
            out.border_rgb[i]=0xff000000u|(((c&0xfefefe)>>1)+((c&0xfcfcfc)>>2)+0x020510);
        }
        const int ox=(frame.width-width)/2,oy=(frame.height-height)/2;
        constexpr Color navy=0x172b49,cream=0xfff9eb,gold=0xffde87,
                        teal=0x97f5ed,coral=0xff9784,muted=0xa0b3c9;
        // Blur a frozen copy of the scene, keeping menu rendering independent
        // of the platform's GPU and avoiding any feedback from previous taps.
        auto mix=[](Color a,Color b,int t){
            const auto rb=(((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8)&0xff00ff;
            const auto g=(((a&0xff00)*(256-t)+(b&0xff00)*t)>>8)&0xff00;
            return 0xff000000u|rb|g;
        };
        const int stride=layer?layer->width:out.width;
        Color* canvas=layer?layer->pixels.data():out.border_rgb.data()+size_t(oy)*stride+ox;
        auto at=[&](int x,int y)->Color&{return canvas[size_t(y)*stride+x];};
        // Average 4x4 tiles before filtering. This avoids stripes from sparse
        // sampling of the pixel art, and keeps the scratch buffer below 64 KiB.
        constexpr int cols=width/4+1,rows=height/4+1;
        std::vector<Color> blur(cols*rows);
        for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){
            unsigned r=0,g=0,b=0;
            for(int j=-2;j<2;++j)for(int i=-2;i<2;++i){
                auto k=size_t(oy+y*4+j)*out.width+ox+x*4+i;
                Color c=!frame.border_rgb.empty()&&frame.border_rgb[k]?frame.border_rgb[k]:palette[frame.pixels[k]];
                r+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;
            }
            blur[y*cols+x]=((r/16)<<16)|((g/16)<<8)|(b/16);
        }
        auto smooth=[&](int base,int step,int count){
            Color last=blur[base];
            for(int i=1;i<count-1;++i){
                const int k=base+i*step;
                const Color center=blur[k];
                blur[k]=mix(center,mix(last,blur[k+step],128),128);
                last=center;
            }
        };
        for(int j=0;j<rows;++j)smooth(j*cols,1,cols);
        for(int i=0;i<cols;++i)smooth(i,cols,rows);
        auto glass=[&](int x,int y,int w,int h,int radius,Color tint,int opacity,int rim,bool frost=false){
            w=px(x+w)-px(x);
            h=px(y+h)-px(y);
            x=px(x);y=px(y);radius=px(radius);
            const float sample_step=64.f/scale;
            for(int j=0;j<h;++j){
                const int v=std::max(0,radius-std::min(j,h-1-j));
                const int light=(h-j)*36/h;
                const Color body=mix(tint,0xbedcff,light);
                for(int i=0;i<w;++i){
                    const int u=std::max(0,radius-std::min(i,w-1-i));
                    int cover=256,edge=0;
                    if(u*u+v*v>=radius*radius){
                        const int dist=int((std::sqrt(float(u*u+v*v))-radius)*256);
                        if(dist>=256)continue;
                        cover=256-dist;
                        edge=rim+light*2;
                    }else if(u*u+v*v>(radius-1)*(radius-1))edge=rim/2;
                    Color& dst=at(x+i,y+j);
                    Color bg=dst;
                    if(frost){
                        const int bx=int(i*sample_step),by=int(j*sample_step);
                        const int k=(by>>8)*cols+(bx>>8);
                        bg=mix(mix(blur[k],blur[k+1],bx&255),
                               mix(blur[k+cols],blur[k+cols+1],bx&255),by&255);
                    }
                    const Color fill=mix(mix(bg,body,opacity),0xe0f6ff,edge);
                    if(layer && (dst>>24)<255){
                        // Preserve coverage on the rounded corners. The outer
                        // shadow blends with the game in the GPU compositor.
                        const int a=frost?cover:opacity*cover/256;
                        const int old=(dst>>24)*(256-a)/256;
                        const Color rgb=mix(dst,frost?fill:body,256*a/std::max(1,a+old));
                        dst=(rgb&0xffffffu)|(Color(std::min(255,a+old))<<24);
                    }else dst=mix(dst,fill,cover);
                }
            }
        };
        auto box=[&](int x,int y,int w,int h,Color c){
            const int x0=px(x),x1=px(x+w),y1=px(y+h);
            for(int j=px(y);j<y1;++j)std::fill_n(&at(x0,j),x1-x0,c|0xff000000u);
        };
        // Sample the original high-density mask once, in physical pixels.
        // At console resolution integrate a whole source cell per output
        // pixel, so thin strokes survive the reduction.
        auto label=[&](int x,int cy,Word word,Color c){
            const int w=std::max(1,int(word.w*scale/density+.5f));
            const int h=std::max(1,int(word.h*scale/density+.5f));
            const int left=px(x),top=px(cy)-h/2;
            auto alpha=[&](int i,int j){
                const int k=j*word.w+i;
                return (word.data[k/4]>>(2*(k%4)))&3;
            };
            for(int j=0;j<h;++j)for(int i=0;i<w;++i){
                int a=0;
                if(scale<=1.5f){
                    const int l=i*word.w/w,r=(i+1)*word.w/w;
                    const int t=j*word.h/h,b=(j+1)*word.h/h;
                    for(int v=t;v<b;++v)for(int u=l;u<r;++u)a+=alpha(u,v);
                    a=a*256/(3*(r-l)*(b-t));
                }else{
                    const int u=std::max(0,(2*i+1)*word.w*128/w-128);
                    const int v=std::max(0,(2*j+1)*word.h*128/h-128);
                    const int l=u>>8,r=std::min(l+1,word.w-1);
                    const int t=v>>8,b=std::min(t+1,word.h-1);
                    const int fx=u&255,fy=v&255;
                    const int above=alpha(l,t)*(256-fx)+alpha(r,t)*fx;
                    const int below=alpha(l,b)*(256-fx)+alpha(r,b)*fx;
                    a=(above*(256-fy)+below*fy)/(256*3);
                }
                if(a){
                    auto& dst=at(left+i,top+j);
                    dst=mix(dst,c,a);
                }
            }
        };
        auto number=[&](int cx,int cy,int value,Color c,int scale){
            static constexpr int glyphs[10][7]={
                {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
                {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
                {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
                {14,17,17,15,1,2,12}};
            int digits=1;
            for(int n=value;n>9;n/=10)++digits;
            int x=cx+((digits*6-1)*scale)/2-5*scale;
            do{
                for(int j=0;j<7;++j)for(int i=0;i<5;++i)
                    if(glyphs[value%10][j]&(16>>i))box(x+i*scale,cy-7*scale/2+j*scale,scale,scale,c);
                x-=6*scale;
                value/=10;
            }while(value);
        };
        auto icon=[&](int x,int cy,const char* const* rows,Color accent,Color line){
            for(int j=0;j<11;++j)for(int i=0;i<11;++i){
                char v=rows[j][i];
                if(v!='.')box(x+3*i,cy-16+3*j,3,3,v=='#'?accent:v=='o'?cream:v=='r'?coral:line);
            }
        };
        static const char* const symbols[5][11]={
            {"....###....","...##.##...","...#...#...","...#.......",".#########.",".#########.",".####x####.",".###xxx###.",".####x####.",".#########.","..#######.."},
            {"...........",".###...###.","#####.#####","##o########","#o#########","###########",".#########.","..#######..","...#####...","....###....",".....#....."},
            {".......#...","......##...",".....###...","....###....","...#######.","..#######..",".#######...","....###....","...###.....","...##......","...#......."},
            {".....r.r...","....rrrrr..","....ooooo..","...ooooox#.","oo.oooooo##","oooooooo.r.",".ooooooo...","..ooooo....","...ooo.....","...#.#.....","..##.##...."},
            {".#.......#.","..#.....#..","...#####...","#.##oxo##.#",".#########.","...##x##...","###xxxxx###","...##x##...",".####x####.","#.#######.#","....###...."}
        };
        constexpr Color accents[]={gold,coral,0xffea82,gold,0xc5a0ff};
        glass(0,6,width,height-6,31,0x0b182a,112,0);
        glass(0,0,width,height-6,31,0x122441,206,72,true);
        // Gold star and a small glint next to the title.
        for(int i=-15;i<=15;++i){
            int span=1+(15-std::abs(i))*(15-std::abs(i))/16;
            box(46-span,41+i,2*span+1,1,gold);
        }
        box(60,22,3,11,teal);box(56,26,11,3,teal);
        label(83,42,title,cream);
        glass(460,17,46,46,22,0xae4957,154,55);
        for(int n=-9;n<=9;++n){
            box(481+n,38+n,4,4,cream);
            box(481+n,38-n,4,4,cream);
        }
        const Word words[]={unlock,score,cheat_text::weapons,rooster,bug};
        constexpr int valueScale=3;
        for(int i=0;i<5;++i){
            const int y=first+i*pitch,cy=y+28;
            const bool active=selected==i;
            const bool enabled=i<2 || (i==2?weapons:forms);
            const Color fg=enabled?cream:muted;
            glass(18,y,width-36,54,20,active?0x166b7b:0x122b49,active?185:enabled?92:120,active?89:22);
            glass(27,cy-21,44,42,20,enabled?(i==1||i==2?0xb9505c:0x217c8e):navy,172,39);
            icon(34,cy,symbols[i],enabled?accents[i]:muted,navy);
            label(86,cy,words[i],fg);
            if(i==1){
                for(int k=0;k<4;++k){
                    int x=246+66*k;
                    bool chosen=interval==values[k];
                    glass(x,cy-19,58,38,15,chosen?0x95eee6:navy,chosen?242:138,41);
                    number(x+29,cy,values[k],chosen?navy:cream,valueScale);
                }
            }else if(!enabled)label(420,cy,locked,fg);
            else if(i==0 && (confirm || unlocked))label(390,cy,unlocked?done:sure,fg);
            else if(i==2){
                // Align the two glyphs with the center of the last score chip.
                constexpr int center=246+66*3+29;
                const int plus=center-3*valueScale;
                box(plus-5*valueScale/2,cy-valueScale/2,5*valueScale,valueScale,fg);
                box(plus-valueScale/2,cy-5*valueScale/2,valueScale,5*valueScale,fg);
                number(center+3*valueScale,cy,3,fg,valueScale);
            }else if(i==0){
                for(int j=-8;j<=8;++j)box(458+8-std::abs(j),cy+j,6,2,fg);
            }
        }
        Word hint=selected==5?resume:selected==0?(confirm?write:all):selected==1?perLife:
                  !in_level?stage:selected==2?(failed?limit:!weapons?unavailable:added?cheat_text::added:grant):
                  special?cheat_text::special:!forms||failed?unavailable:apply;
        label(32,406,hint,confirm?gold:teal);
        if(selected==2 && added && !failed)number(170,406,added,teal,2);
        glass(412,387,94,38,18,selected==5?0x166b7b:navy,selected==5?215:98,selected==5?110:36);
        label(437,406,back,cream);
    }
};
} // namespace shin
