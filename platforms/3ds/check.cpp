#include "game/level_runtime.hpp"
#include "video.hpp"
#include "ima.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <fstream>

// Native smoke check against the same staged archive and portable render/audio code.
int main(){
    const char* path="build/ctr/romfs/RESOURCE.RES";
    shin::AssetStore assets(path);
    auto palette=assets.palette("shin.pal");
    std::vector<uint16_t> lcd(400*240);
    for(int stage=0;stage<7;++stage){
        assets.release_images();
        shin::LevelRuntime game(assets,path,stage);
        game.original_sound=[](unsigned){return 1;};
        shin::IndexedSurface f(800,480);
        f.origin_x=80;
        for(int i=0;i<40;++i){
            f.skip_raster=i%3!=0;
            f.half_sample=i>=20;
            game.tick({},f);
        }
        ctr::present(f,palette,lcd.data(),false);
        assert(std::any_of(lcd.begin(),lcd.end(),[&](uint16_t c){return c!=lcd[0];}));
        std::cout<<"stage "<<stage+1<<" OK\n";
    }
    shin::IndexedSurface full(800,480),half(800,480),tile(51,59);
    for(size_t i=0;i<tile.pixels.size();++i)tile.pixels[i]=i%256;
    half.half_sample=true;
    for(int x=-47;x<800;x+=39)for(int y=-49;y<480;y+=35){
        full.blit(tile,x,y,(x&1)!=0);
        half.blit(tile,x,y,(x&1)!=0);
    }
    std::vector<uint16_t> other(lcd.size());
    ctr::present(full,palette,lcd.data(),false);
    ctr::present(half,palette,other.data(),false);
    assert(lcd==other);
    for(int i=0;i<256;++i){
        uint32_t c=palette[i];
        assert(ctr::rgb565(ctr::lanes(c)*4)==((c>>8&0xf800)|(c>>5&0x7e0)|(c>>3&31)));
    }
    uint8_t block[ctr::blockBytes];
    int16_t decoded[2*ctr::blockFrames];
    size_t blocks=0;
    for(int i=1;i<=14;++i){
        char name[64];
        std::snprintf(name,sizeof(name),"build/ctr/romfs/bgm/%02d.ima",i);
        std::ifstream in(name,std::ios::binary);
        assert(in);
        int peak=0;
        while(in.read(reinterpret_cast<char*>(block),sizeof(block))){
            assert(ctr::decodeBlock(block,decoded));
            ++blocks;
            for(auto v:decoded)peak=std::max(peak,std::abs(int(v)));
        }
        assert(in.eof()&&!in.gcount()&&peak>0);
    }
    std::cout<<"LCD samples match, 14 tracks, "<<blocks<<" blocks decoded\n";
}
