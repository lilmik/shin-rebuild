#pragma once
#include <3ds.h>
#include <opendsp.h>
#include "ima.hpp"
#include <array>
#include <cctype>
#include <cstdio>
#include <string>
#include <utility>

namespace ctr {
class Audio {
    static constexpr int blocks=4, frames=blocks*blockFrames;
    static constexpr int buffers=8, voices=8;
    struct Voice {
        ndspWaveBuf wave{};
        std::string name;
        unsigned id=0;
        size_t capacity=0;
    };
    Voice voice[voices];
    ndspWaveBuf queue[buffers]{};
    int16_t* pcm=nullptr;
    FILE* file=nullptr;
    int head=0;
    unsigned current=0;
    bool initialized=false, quiet=false;

    static std::string key(std::string name) {
        auto slash=name.find_last_of("/\\");
        if(slash!=name.npos)name.erase(0,slash+1);
        auto dot=name.rfind('.');
        if(dot!=name.npos)name.resize(dot);
        for(char& c:name)c=char(std::tolower(static_cast<unsigned char>(c)));
        return name;
    }
    static void mix(int ch,float volume) {
        float levels[12]={volume,volume};
        ndspChnSetMix(ch,levels);
    }
    bool fill(ndspWaveBuf& w) {
        uint8_t data[blockBytes*blocks];
        size_t n=std::fread(data,1,sizeof(data),file);
        if(n<sizeof(data)){
            if(std::ferror(file)||n%blockBytes)return false;
            std::rewind(file);
            if(std::fread(data+n,1,sizeof(data)-n,file)!=sizeof(data)-n)return false;
        }
        for(int b=0;b<blocks;++b)
            if(!decodeBlock(data+b*blockBytes,w.data_pcm16+b*blockFrames*2))return false;
        DSP_FlushDataCache(w.data_pcm16,frames*4);
        ndspChnWaveBufAdd(0,&w);
        return true;
    }
public:
    Audio() {
        initialized=R_SUCCEEDED(opendspInit());
        if(!initialized)return;
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        for(int ch=0;ch<=voices;++ch){
            ndspChnReset(ch);
            ndspChnSetInterp(ch,NDSP_INTERP_LINEAR);
            ndspChnSetRate(ch,ch?22050:32000);
            ndspChnSetFormat(ch,ch?NDSP_FORMAT_MONO_PCM16:NDSP_FORMAT_STEREO_PCM16);
            mix(ch,ch?1.f:.75f);
        }
        pcm=static_cast<int16_t*>(linearAlloc(buffers*frames*4));
    }
    Audio(const Audio&)=delete;
    ~Audio(){
        if(!initialized)return;
        stop_music();
        stop_effects();
        opendspExit();
        for(auto& v:voice)if(v.wave.data_pcm16)linearFree(v.wave.data_pcm16);
        if(pcm)linearFree(pcm);
    }
    bool enabled()const{return pcm!=nullptr;}
    void stop_music(){
        if(file){ndspChnWaveBufClear(0);std::fclose(file);file=nullptr;}
        current=0;
    }
    void music(unsigned track,bool restart=false){
        if(!pcm||(!restart&&track==current))return;
        stop_music();
        if(track<2||track>15)return;
        char path[40];
        std::snprintf(path,sizeof(path),"romfs:/bgm/%02u.ima",track-1);
        file=std::fopen(path,"rb");
        if(!file)return;
        current=track;
        head=0;
        for(int i=0;i<buffers;++i){
            auto& w=queue[i];
            w={};
            w.data_pcm16=pcm+i*frames*2;
            w.nsamples=frames;
            if(!fill(w)){stop_music();break;}
        }
    }
    void pump(bool dialogue){
        if(!initialized)return;
        if(quiet!=dialogue){quiet=dialogue;mix(0,quiet?.5f:.75f);}
        // Always requeue in playback order, even when a slow frame crossed slot zero.
        for(int i=0;file&&i<buffers&&queue[head].status==NDSP_WBUF_DONE;++i){
            if(!fill(queue[head]))stop_music();
            head=(head+1)%buffers;
        }
    }
    void stop_effects(){
        if(initialized)for(int i=0;i<voices;++i)ndspChnWaveBufClear(i+1);
    }
    void stop_file(const std::string& name){
        const auto k=key(name);
        if(initialized)for(int i=0;i<voices;++i)
            if(voice[i].name==k)ndspChnWaveBufClear(i+1);
    }
    void stop(unsigned id){
        if(initialized)for(int i=0;i<voices;++i)
            if(voice[i].id==id)ndspChnWaveBufClear(i+1);
    }
    void sound(const std::string& name,bool loop=false,unsigned id=0){
        if(!initialized)return;
        auto k=key(name);
        int slot=-1;
        for(int i=0;i<voices;++i){
            auto& v=voice[i];
            if(v.wave.status==NDSP_WBUF_PLAYING||v.wave.status==NDSP_WBUF_QUEUED){
                if(loop&&v.name==k)return;
                continue;
            }
            if(slot<0)slot=i;
            if(v.name==k){slot=i;break;}
        }
        if(slot<0)return;
        auto& v=voice[slot];
        if(v.name!=k){
            auto* f=std::fopen(("romfs:/sfx/"+k+".pcm").c_str(),"rb");
            if(!f)return;
            std::fseek(f,0,SEEK_END);
            long length=std::ftell(f);
            std::rewind(f);
            if(length<=0||length>600000||length%2){std::fclose(f);return;}
            size_t size=size_t(length);
            v.name.clear();
            if(v.capacity<size){
                if(v.wave.data_pcm16)linearFree(v.wave.data_pcm16);
                v.wave={};
                v.wave.data_pcm16=static_cast<int16_t*>(linearAlloc(size));
                v.capacity=v.wave.data_pcm16?size:0;
            }
            bool ok=v.capacity>=size&&std::fread(v.wave.data_pcm16,1,size,f)==size;
            std::fclose(f);
            if(!ok)return;
            v.wave.nsamples=size/2;
            DSP_FlushDataCache(v.wave.data_pcm16,size);
            v.name=k;
        }
        v.id=id;
        v.wave.looping=loop;
        ndspChnWaveBufAdd(slot+1,&v.wave);
    }
    int original(unsigned id){
        static const std::pair<unsigned,const char*> names[]={
#include "platform/sound_bindings.inc"
        };
        for(auto& entry:names)if(entry.first==id){sound(entry.second,false,id);return 1;}
        return 0;
    }
};
}
