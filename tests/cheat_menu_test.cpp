#include "game/cheat_menu.hpp"
#include <stdexcept>
#include <iostream>

using namespace shin;
static void require(bool v,const char* msg) {
    if(!v)throw std::runtime_error(msg);
}
static void check_panel_art(){
    CheatPanel panel;
    panel.weapons=panel.forms=panel.in_level=true;
    IndexedSurface background(854,480),dimmed;
    CheatPanel::Layer layer;
    panel.render(dimmed,background,{},&layer,2.f);
    // At 2x each pixel-art cell is a solid 6x6 block. Both tips taper
    // to one cell, with a continuous band through the middle.
    const int bolt_top=2*(CheatPanel::first+2*CheatPanel::pitch+28-16);
    for(int row=0;row<66;++row){
        const auto start=layer.pixels.begin()+(bolt_top+row)*layer.width+2*34;
        const auto ink=std::count(start,start+66,0xffffea82u);
        require(ink>0 && ink%6==0,"bolt pixel grid");
        if(row<6 || row>=60)require(ink==6,"bolt tip");
    }
    auto ink_height=[&](int row,int left,int right){
        const int middle=2*(CheatPanel::first+row*CheatPanel::pitch+28);
        int count=0;
        for(int y=middle-32;y<middle+32;++y){
            auto start=layer.pixels.begin()+y*layer.width;
            count+=std::find(start+2*left,start+2*right,0xfffff9ebu)!=start+2*right;
        }
        return count;
    };
    const int score=ink_height(1,246,304);
    require(score>0 && ink_height(2,440,505)==score,"weapon and score digit heights");
    require(!ink_height(3,420,505) && !ink_height(4,420,505),"unexpected transformation arrows");
    require(ink_height(0,420,505)>0,"missing unlock arrow");
}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    check_panel_art();
    AssetStore assets(argv[1]);
    ProgressSave progress;
    StageSelect selection(progress.stages,progress.bonus);
    CheatMenu menu;
    CheatInput toggle{true},ok{},back{},up{},down{},left{},right{};
    ok.accept=back.back=up.up=down.down=left.left=right.right=true;
    unsigned time=100;
    auto update=[&](CheatInput keys,LevelRuntime* level=nullptr){
        return menu.update(keys,true,level,progress,level?nullptr:&selection,time+=16);
    };
    auto press=[&](CheatInput key,LevelRuntime* level=nullptr){
        update(key,level);
        update({},level);
    };
    require(!menu.touch_down(35,430,854,480,false),"blocked scene");
    require(!menu.touch_down(117,356,854,480,true),"pad must not open cheats");
    require(menu.touch_down(48,435,854,480,true),"Shiro hit");
    update({});
    require(menu.open() && menu.blocking(),"touch open");
    unsigned frozen=menu.game_time(time);
    time+=8000;
    require(menu.game_time(time)==frozen,"pause time");
    require(!update(ok)&&!update(ok)&&progress.stages==1,"accidental save");
    update({});
    press(up);
    require(menu.selected()==5,"up must wrap to back");
    press(down);
    require(!update(ok) && progress.stages==1,"leaving row must cancel confirmation");
    update({});
    require(update(ok) && progress.stages==7 && selection.draw(0).size()>=16,"unlock not applied");
    for(bool b:progress.bonus)require(b,"bonus locked");
    require(!update(ok),"double save");
    update(down);update({});
    require(menu.selected()==1,"key down");
    update(left);update(left);
    require(extra_life_score_interval==50,"edge-triggered adjustment");
    update({});
    update(back);
    require(!menu.open() && menu.blocking() && menu.game_time(time)==frozen,"resume clock");
    update({});
    require(!menu.blocking() && menu.game_time(time)==frozen,"waiting for release");
    press(toggle);
    press(up);
    press(up);
    require(menu.selected()==1,"skip locked rows upwards");
    press(right);
    require(extra_life_score_interval==100,"right adjustment");
    for(int value:CheatPanel::values){
        update(ok);update(ok);update({});
        require(extra_life_score_interval==value,"Enter must advance one interval per press");
    }
    update(down);update(down);update({});
    require(menu.selected()==5,"skip locked rows downwards without repeating");
    press(down);
    require(menu.selected()==0 && !update(ok),"completed unlock remains focusable");
    update({});
    press(up);
    update(ok);update(ok);
    require(!menu.open() && menu.blocking(),"Enter on back must wait for release");
    update({});
    require(!menu.blocking(),"release Enter on back");
    LevelRuntime world(assets,argv[1],0);
    update(toggle,&world);update({},&world);
    for(auto [w,h]:{std::pair{640,480},std::pair{800,480},std::pair{1066,480},std::pair{640,520}}){
        IndexedSurface f(w,h,11);
        const auto& preview=menu.display(f,assets.palette("shin.pal"));
        require(preview.border_rgb.size()==f.pixels.size() && f.border_rgb.empty(),"nondestructive overlay");
        for(int j=0;j<4;++j){
            require(menu.touch_down((w-528)/2+275+j*66,(h-446)/2+167,w,h,true),"score hit");
            update({},&world);
            require(extra_life_score_interval==CheatPanel::values[j],"score choice");
        }
    }
    {
        IndexedSurface frozen_scene(1067,480,11);
        const auto colors=assets.palette("shin.pal");
        for(float scale:{.5f,1.f,1.5f,1.66f,2.25f,3.f,4.5f}){
            const auto view=menu.layers(frozen_scene,colors,scale);
            const auto& layer=view.panel;
            const auto density=std::min(scale,3.5f);
            require(view.upload && layer.width==int(528*density+.5f) &&
                    layer.height==int(446*density+.5f),"dialog resolution");
            require(layer.pixels.size()==size_t(layer.width)*layer.height &&
                    layer.pixels.front()==0 && (layer.pixels[size_t(layer.height/2)*layer.width+layer.width/2]>>24)==255,
                    "modal transparency");
            require(view.background.width==1067 && view.background.height==480 &&
                    std::all_of(view.background.border_rgb.begin(),view.background.border_rgb.end(),
                                [&](auto c){return c==view.background.border_rgb.front();}),
                    "UI must not be baked into the frozen scene");
            require(!menu.layers(frozen_scene,colors,scale).upload,"unchanged dialog uploaded twice");
        }
        press(up,&world);
        require(menu.layers(frozen_scene,colors,4.5f).upload,"focus change must repaint");
        press(up,&world);
        require(menu.selected()==5 && menu.layers(frozen_scene,colors,2.25f).upload,"paint back focus");
    }
    int ammo=world.player.at(0xe0);
    menu.touch_down(320,245,640,480,true);
    update({},&world);update({},&world);
    require(world.player.at(0xe0)==ammo+3,"single tap");
    update(ok,&world);update(ok,&world);update({},&world);
    require(world.player.at(0xe0)==ammo+6,"Enter after tap must grant once");
    press(down,&world);
    require(menu.selected()==3,"key navigation from touched row");
    menu.touch_down(320,310,640,480,true);
    update(down,&world);
    require(!menu.open()&&world.player.at(0x5c)==7,"touch transformation");
    update({});
    press(toggle,&world);
    for(int row:{1,2,3,4,5}){
        press(down,&world);
        require(menu.selected()==row,"missing keyboard row in normal stage");
    }
    press(ok,&world);
    require(!menu.blocking() && world.player.at(0x5c)==7,"back applied a transformation");
    press(toggle,&world);
    press(up,&world);press(up,&world);press(ok,&world);
    require(!menu.blocking() && world.player.at(0x5c)==12,"keyboard transformation");
    for(int stage:{2,3}){
        LevelRuntime flight(assets,argv[1],stage);
        const auto original=flight.player.words;
        update(toggle,&flight);update({},&flight);
        for(int y:{310,366}){
            menu.touch_down(320,y,640,480,true);
            update({},&flight);
            press(ok,&flight);
            require(menu.open() && flight.player.words==original,"special stage transformed");
        }
        press(up,&flight);
        require(menu.selected()==2,"skip unavailable forms from locked touch selection");
        press(down,&flight);
        require(menu.selected()==5,"skip unavailable forms going down");
        press(up,&flight);
        require(menu.selected()==2,"skip unavailable forms going up");
        menu.touch_down(540,56,640,480,true);
        update({},&flight);update({},&flight);
        require(!menu.blocking(),"touch close");
    }
    std::cout<<"Cheat menu touch, keys, progress, clocks and stage restrictions passed\n";
}
