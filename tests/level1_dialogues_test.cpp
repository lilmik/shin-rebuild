#include "../src/game/level1_dialogues.hpp"
#include <cassert>
#include <filesystem>
int main(int argc,char**argv){if(argc!=2)return 1;shin::AssetStore assets(argv[1]);shin::IndexedSurface f(640,480);shin::PlayerPayload p;p.at(0x5c)=9;shin::Level1Dialogues d;std::vector<std::string> sounds;auto audio=[&](const char*s){
 auto file=std::filesystem::path(argv[1]).parent_path()/s;
 if(!std::filesystem::exists(file))file.replace_extension(".flac");
 std::ifstream voice(file,std::ios::binary);assert(voice.good());sounds.push_back(s);};auto pc=[](auto&p){p.at(12)=100;p.at(0x58)=0;};auto ac=[](auto&a){a.y=100;a.vy=0;};assert(d.start(0x41,p,100,0));assert(p.at(0x5c)==20&&d.actors.size()==3);d.tick(p,4030,false,0,0,assets,f,audio,pc,ac);assert(d.phase()==0);d.tick(p,4031,false,0,0,assets,f,audio,pc,ac);assert(d.phase()==1&&p.at(0x5c)==21);d.tick(p,7111,false,0,0,assets,f,audio,pc,ac);assert(d.actors[0].speaking);assert(d.tick(p,39751,false,0,0,assets,f,audio,pc,ac));
 // Dialogue completion resets the player to the idle animation.
 assert(!d.active()&&d.phase()==9);
 assert(p.at(0x5c)==0&&p.at(0x18)==0x45c714&&p.at(0x24)==1&&p.at(0x28)==100);
 int resumed=0;d.resume_enemy=[&](const auto&a){assert(a.identity==3);++resumed;};assert(d.start(0x75,p,0,0));d.tick(p,740,false,0,0,assets,f,audio,pc,ac);assert(d.phase()==0);d.tick(p,741,false,0,0,assets,f,audio,pc,ac);assert(d.phase()==1&&p.at(0x5c)==108);assert(d.tick(p,12161,false,0,0,assets,f,audio,pc,ac));assert(resumed==1&&d.actors[0].removed);assert(d.start(0x75,p,0,0));d.tick(p,1,true,0,0,assets,f,audio,pc,ac);assert(d.tick(p,2,false,0,0,assets,f,audio,pc,ac));assert(resumed==2);}

