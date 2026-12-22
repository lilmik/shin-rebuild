#include "../src/game/level_runtime.hpp"
#include <iostream>
int main(int argc,char**argv){if(argc!=2)return 1;shin::AssetStore assets(argv[1]);shin::LevelRuntime level(assets,argv[1],0);shin::IndexedSurface frame(640,480);shin::InputState input;for(int i=0;i<20;++i)level.tick(input,frame);if(level.player.at(12)!=199)return 2;std::cout<<"real map/player/terrain/render integrated for 20 updates\n";
 shin::LevelRuntime run(assets,argv[1],0);
 shin::IndexedSurface wide(1066,480);
 input.message(0x100,39);
 int floor=0,base=0,apex=0,start_x=0;
 for(int i=0;i<400;++i){
  wide.origin_x=213;
  input.message(i>=350 && i<361?0x100:0x101,38);
  run.mobile_safe_camera(wide.width,wide.origin_x);
  run.tick(input,wide);
  if(i==349){
   base=run.camera_y();floor=apex=run.player.at(12);start_x=run.camera_x();
  }
  if(i>=350){
   if(run.camera_y()!=base)return 3;
   apex=std::min(apex,run.player.at(12));
  }
 }
 if(run.camera_x()<=start_x || floor-apex!=105 || run.player.at(12)!=floor)return 4;
}
