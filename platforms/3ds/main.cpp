#include "game/level_runtime.hpp"
#include "game/stage_intro.hpp"
#include "game/story_panel.hpp"
#include "game/stage_select.hpp"
#include "game/menu_audio.hpp"
#include "game/startup_sequence.hpp"
#include "game/options.hpp"
#include "game/settings.hpp"
#include "game/progress_save.hpp"
#include "game/cheat_menu.hpp"
#include "core/update_clock.hpp"
#include "video.hpp"
#include "audio.hpp"
#include <sys/stat.h>

extern "C" {
    // Keep exception handling, I/O and the game loop off the small default stack.
    u32 __stacksize__=512*1024;
}

namespace {
constexpr auto archive="romfs:/RESOURCE.RES";
constexpr auto savePath="sdmc:/3ds/SHIN/progress.dat";
unsigned millis(){return unsigned(osGetTime());}
uint16_t* screen(){
    return reinterpret_cast<uint16_t*>(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,nullptr,nullptr));
}
void flip(){
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
}
enum class Scene { logo, menu, options, settings, select, intro, play };
struct Game {
    ctr::Audio audio;
    shin::AssetStore assets{archive};
    shin::IndexedSurface frame{800,480};
    ctr::Palette palette=assets.palette("ss.pal");
    shin::ProgressSave progress;
    shin::CheatMenu cheats;
    shin::SplashSequence logos;
    shin::MainMenu menu{0};
    shin::StageSelect select{1,{}};
    shin::OptionMenu options;
    shin::SpeedConfig speed;
    std::unique_ptr<shin::SettingsMenu> settings;
    std::unique_ptr<shin::StageIntro> intro;
    std::unique_ptr<shin::LevelRuntime> level;
    shin::InputState input;
    Scene scene=Scene::logo;
    bool quit=false,bonus=false,smooth=true,saveFailed=false,dirty=true;
    int shownLogo=-1;
    std::vector<shin::MenuDraw> previousDraws;
    unsigned noiseTime=0,noiseFrame=0;
    int scroll=0,lastPanel=-1;

    unsigned gameTime(){return cheats.game_time(millis());}
    bool cheatAvailable()const{
        if(scene==Scene::menu||scene==Scene::select)return true;
        return scene==Scene::play&&level&&!bonus&&level->player_control_available();
    }

    Game(){
        progress.load(savePath);
        shin::load_game_rules("sdmc:/3ds/SHIN/gameplay.ini");
    }
    void save(){
        std::string error;
        saveFailed=!progress.try_save(savePath,error);
    }
    void reset(Scene next){
        audio.stop_effects();
        intro.reset();
        settings.reset();
        level.reset();
        frame.skip_raster=false;
        frame.half_sample=false;
        frame.player_draws.clear();
        frame.border_rgb.clear();
        previousDraws.clear();
        assets.release_images();
        input={};
        scene=next;
        bonus=false;
    }
    void mainMenu(){
        reset(Scene::menu);
        menu=shin::MainMenu(gameTime());
        palette=assets.palette(shin::MainMenu::palette());
        audio.music(2);
    }
    void selectMenu(){
        reset(Scene::select);
        select=shin::StageSelect(progress.stages,progress.bonus);
        palette=assets.palette("shin.pal");
        audio.music(3);
    }
    void start(int n,int mini=-1){
        reset(mini<0?Scene::intro:Scene::play);
        bonus=mini>=0;
        audio.stop_music();
        palette=assets.palette("shin.pal");
        level=std::make_unique<shin::LevelRuntime>(assets,archive,n);
        level->unlock_bonus=[this](int i){if(!bonus&&progress.unlock(i))save();};
        level->clock_ms=[this](){return gameTime();};
        level->play_sound_file=[this](auto& f){audio.sound(f);};
        level->play_sound_loop=[this](auto& f){audio.sound(f,true);};
        level->stop_sound_file=[this](auto& f){audio.stop_file(f);};
        level->original_sound=[this](unsigned id){return audio.original(id);};
        level->play_music=[this](unsigned t){audio.music(t);};
        level->stop_music=[this](){audio.stop_music();};
        level->change_palette=[this](const char* p){palette=assets.palette(p);};
        if(bonus){
            static constexpr unsigned callbacks[]={0x401d10,0x41c810,0x41ba30,0x43d120,0x4245a0};
            shin::game::EntityPayload e;
            level->call(callbacks[mini],level->player,e,{});
        }else{
            intro=std::make_unique<shin::StageIntro>(n,true);
            audio.music(n+4);
        }
    }
    void draw(const std::vector<shin::MenuDraw>& list){
        if(frame.skip_raster)return;
        auto same=[](const auto& a,const auto& b){
            return a.x==b.x&&a.y==b.y&&a.resource==b.resource&&a.color_key==b.color_key;
        };
        if(!dirty&&list.size()==previousDraws.size()){
            if(std::equal(list.begin(),list.end(),previousDraws.begin(),same))return;
            // TV noise is behind the preview bubble. Repaint just these two
            // layers when navigation and cartridge selection haven't changed.
            if(scene==Scene::select&&list.size()>2&&same(list[0],previousDraws[0])&&
               std::equal(list.begin()+2,list.end(),previousDraws.begin()+2,same)){
                for(const auto& d:list)
                    if(&d==&list[1]||d.resource.rfind("svbubl",0)==0)
                        frame.blit(assets.image(d.resource),d.x,d.y,d.color_key);
                previousDraws[1]=list[1];
                dirty=true;
                return;
            }
        }
        previousDraws=list;
        dirty=true;
        if(scene==Scene::intro){shin::blit_story_layers(frame,assets,list);return;}
        frame.clip_core=false;
        frame.border_rgb.clear();
        frame.clear();
        for(const auto& d:list)frame.blit(assets.image(d.resource),d.x,d.y,d.color_key);
    }
    void play(){
        dirty=true;
        level->tick(input,frame);
        if(level->completed()){
            int n=level->stage_index();
            if(progress.complete(n))save();
            if(n==6){selectMenu();return;}
            auto previous=level->player;
            start(n+1);
            for(unsigned o=0x70;o<=0x8c;o+=4)level->player.at(o)=previous.at(o);
            for(unsigned o=0xc8;o<=0xfc;o+=4)level->player.at(o)=previous.at(o);
            if(n==0)level->player.at(0x8c)+=3;
        }else if(level->wants_menu()||(bonus&&!level->subgame_active()))selectMenu();
    }
    void update(u32 held,u32 down){
        frame.origin_x=80;
        frame.origin_y=0;
        bool mini=level&&level->subgame_active();
        bool active=scene==Scene::play&&!mini&&!level->paused()&&!level->game_over();
        bool jump=active&&(held&KEY_B);
        bool escape=(down&KEY_SELECT)||(!level&&(down&KEY_B));
        bool left=held&KEY_LEFT,right=held&KEY_RIGHT,up=held&KEY_UP,dn=held&KEY_DOWN;
        bool space=(held&KEY_Y)||((mini||intro||(level&&level->game_over()))&&(held&KEY_A));
        bool enter=(held&KEY_START)||((!level||level->paused()||level->cinematic_active())&&(held&KEY_A));
        auto key=[&](unsigned k,bool pressed){input.message(pressed?0x100:0x101,k);};
        key(37,left); key(39,right); key(38,up||jump); key(40,dn);
        key(32,space); key(13,enter); key(117,mini&&(held&KEY_X));
        if(level&&escape){selectMenu();return;}
        switch(scene){
        case Scene::logo:{
            auto f=logos.update();
            if(f.transition){mainMenu();draw(menu.update(gameTime(),{}).draws);break;}
            if(f.palette_phase>=0)palette=assets.palette(f.palette_phase?"rw.pal":"ss.pal");
            if(shownLogo!=f.image_phase){
                shownLogo=f.image_phase;
                frame.blit(assets.image(f.image_phase?"rw.app":"ss.app"),0,0,false);
                dirty=true;
            }
            break;
        }
        case Scene::menu:{
            if(escape){mainMenu();break;}
            auto f=menu.update(gameTime(),{up,dn,enter});
            draw(f.draws);
            shin::dispatch_menu_audio(f,[&](unsigned t,bool r){audio.music(t,r);},
                [&](){audio.stop_music();},[&](auto& file){audio.sound(file);});
            shin::stop_menu_idle_audio(f,[&](auto& file){audio.stop_file(file);});
            if(f.action==shin::MenuAction::start_game)selectMenu();
            else if(f.action==shin::MenuAction::options){scene=Scene::options;options={};}
            else if(f.action==shin::MenuAction::quit)quit=true;
            break;
        }
        case Scene::options:{
            auto f=options.update({up,dn,enter,escape});
            draw(f.draws);
            if(f.stop_cd)audio.stop_music();
            if(f.action==shin::OptionAction::main_menu)mainMenu();
            else if(f.action!=shin::OptionAction::none){
                scene=Scene::settings;
                settings=std::make_unique<shin::SettingsMenu>(
                    f.action==shin::OptionAction::choice_zero_callback_42f9a0?
                    shin::SettingsMenu::speed_mode:shin::SettingsMenu::scroll_mode,speed);
            }
            break;
        }
        case Scene::settings:{
            auto f=settings->update({up,dn,left,right,enter,escape},speed,scroll);
            draw(f.draws);
            if(f.stop_cd)audio.stop_music();
            if(f.action==shin::SettingsFrame::manual_speed)
                settings=std::make_unique<shin::SettingsMenu>(shin::SettingsMenu::speed_slider,speed);
            else if(f.action==shin::SettingsFrame::option_menu){settings.reset();scene=Scene::options;options={};}
            else if(f.action==shin::SettingsFrame::main_menu)mainMenu();
            else if(f.action==shin::SettingsFrame::benchmark_auto||f.action==shin::SettingsFrame::benchmark_manual){
                unsigned begin=millis();
                for(int i=0;i<10;++i)frame.blit(assets.image("tt0001.app"),0,0,true);
                shin::SettingsMenu::complete_calibration(speed,millis()-begin,f.action==shin::SettingsFrame::benchmark_auto);
                mainMenu();
            }
            break;
        }
        case Scene::select:{
            if(gameTime()-noiseTime>=100){noiseTime=gameTime();++noiseFrame;}
            draw(select.draw(noiseFrame));
            auto f=select.update({left,right,up,dn,space,enter,escape});
            if(f.action==shin::SelectResult::main_menu)mainMenu();
            else if(f.action==shin::SelectResult::start_stage)start(f.index);
            else if(f.action==shin::SelectResult::start_bonus)start(f.index==3?1:0,f.index);
            break;
        }
        case Scene::intro:{
            auto f=intro->update(gameTime(),space);
            draw(f.draws);
            for(auto id:f.stop_sounds)audio.stop(id);
            for(auto id:f.sounds)audio.original(id);
            if(f.action==shin::CutsceneFrame::resume_level){
                intro.reset();
                scene=Scene::play;
                if(space)audio.stop_effects();
            }
            break;
        }
        case Scene::play: play();break;
        }
    }
    void panel(){
        int state=int(scene)+16*smooth+32*saveFailed;
        if(level)state+=64*(1+level->stage_index())+512*level->subgame_active()+1024*level->paused();
        if(cheatAvailable())state+=2048;
        if(cheats.open())state+=4096;
        if(state==lastPanel)return;
        dirty=true;
        lastPanel=state;
        consoleClear();
        printf("\x1b[3;3H\x1b[36mSHIN  /  REBUILD\x1b[0m");
        if(level)printf("\x1b[3;29HSTAGE %d",level->stage_index()+1);
        printf("\x1b[5;3H------------------------------------\n\n");
        if(cheats.open())printf("   D-PAD      Choose / Adjust\n\n   A          Confirm\n\n   B / L      Back\n");
        else if(intro)printf("   A / Y      Skip intro\n");
        else if(level&&level->subgame_active())printf("   D-PAD      Move / Flags\n\n   A / Y      Action\n\n   X          Leave minigame\n");
        else if(level&&level->paused())printf("   UP / DOWN  Choose item\n\n   A / START  Resume\n");
        else if(level)printf("   D-PAD      Move\n\n   B          Jump / Flap\n\n   Y          Space / Action\n\n   START      Items / Dialogue\n");
        else printf("   D-PAD      Navigate\n\n   A / START  Confirm\n\n   B          Back\n\n   Y          Stage / Minigame\n");
        if(!cheats.open()){
            printf("\x1b[17;3HSELECT     Back\x1b[19;3HR          Filter: %s",smooth?"Smooth":"Pixel");
            if(cheatAvailable())printf("\x1b[21;3HL          Cheats");
        }
        printf("\x1b[23;3H------------------------------------");
        if(!audio.enabled())printf("\x1b[25;3HAudio unavailable (OpenDSP)");
        if(saveFailed)printf("\x1b[27;3HSave failed - check SD card");
    }
    void run(){
        shin::UpdateClock clock;
        unsigned begin=millis();
        u32 pending=0;
        while(!quit&&aptMainLoop()){
            hidScanInput();
            pending|=hidKeysDown();
            auto held=hidKeysHeld();
            const bool available=cheatAvailable();
            const auto key=[&](u32 mask){return ((held|pending)&mask)!=0;};
            const shin::CheatInput controls{key(KEY_L),key(KEY_UP),key(KEY_DOWN),
                key(KEY_LEFT),key(KEY_RIGHT),key(KEY_A),key(KEY_B)};
            if(cheats.update(controls,available,available&&scene==Scene::play?level.get():nullptr,
                              progress,scene==Scene::select?&select:nullptr,millis()))save();
            if(cheats.blocking()){
                // Do not replay elapsed game ticks or forward A/B into the scene.
                clock.reset();
                input={};
                if(pending)dirty=true;
                pending=0;
                audio.pump(false);
                panel();
                if(dirty){
                    ctr::present(cheats.display(frame,palette),palette,screen(),smooth);
                    flip();
                    dirty=false;
                }else gspWaitForVBlank();
                continue;
            }
            if((pending&KEY_R)&&!(level&&level->paused())){smooth=!smooth;dirty=true;pending&=~KEY_R;}
            auto interval=shin::UpdateClock::display_ns;
            if(scene==Scene::play&&!level->paused()&&!level->game_over()&&speed.speed_value!=16)
                interval=int64_t(std::clamp(speed.speed_value,1,209))*1000000;
            auto count=clock.due(int64_t(millis()-begin)*1000000,interval);
            bool transitioning=false;
            for(unsigned i=0;i<count&&!quit;++i){
                auto old=scene;
                frame.half_sample=!smooth&&scene==Scene::play;
                frame.skip_raster=i+1<count&&scene!=Scene::logo&&
                    (scene!=Scene::play||level->subgame_active()||(!level->paused()&&!level->game_over()&&
                    !(held&(KEY_START|KEY_A))&&!input.read(0x46d4ec)));
                update(held|pending,pending);
                frame.skip_raster=false;
                pending=0;
                if(scene!=old){
                    clock.reset();
                    dirty=false;
                    transitioning=true;
                    break;
                }
            }
            audio.pump(intro||(level&&level->cinematic_active()));
            if(transitioning)continue;
            panel();
            if(dirty){
                ctr::present(frame,palette,screen(),smooth);
                flip();
                dirty=false;
            }else gspWaitForVBlank();
        }
        if(saveFailed)save();
    }
};
}

int main(){
    gfxInit(GSP_RGB565_OES,GSP_RGB565_OES,false);
    consoleInit(GFX_BOTTOM,nullptr);
    osSetSpeedupEnable(true);
    mkdir("sdmc:/3ds",0777);
    mkdir("sdmc:/3ds/SHIN",0777);
    bool mounted=R_SUCCEEDED(romfsInit());
    try{
        if(!mounted)throw std::runtime_error("RomFS mount failed");
        {
            ctr::Dedication dedication("romfs:/dedication.ppm");
            unsigned begin=millis();
            for(;;){
                if(!aptMainLoop()){romfsExit();gfxExit();return 0;}
                unsigned elapsed=millis()-begin;
                if(elapsed>=5000)break;
                dedication.render(elapsed,screen());
                flip();
            }
        }
        std::make_unique<Game>()->run();
    }catch(const std::exception& e){
        consoleClear();
        printf("SHIN 3DS error\n%s\n\nSTART to exit",e.what());
        if(auto* log=std::fopen("sdmc:/3ds/SHIN/error.log","a")){
            std::fprintf(log,"%s\n",e.what());
            std::fclose(log);
        }
        while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    }
    if(mounted)romfsExit();
    gfxExit();
    return 0;
}
