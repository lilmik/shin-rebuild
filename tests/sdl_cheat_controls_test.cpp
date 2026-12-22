#include "../platforms/desktop/cheat_controls.hpp"
#include <array>
#include <iostream>
#include <stdexcept>

using namespace shin;
static void require(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}

int main() {
    desktop::CheatControls controls;
    CheatMenu menu;
    ProgressSave progress;
    unsigned now=0;
    auto dispatch=[&](CheatInput input){
        menu.update(input,true,nullptr,progress,nullptr,now++);
    };
    auto key=[&](SDL_Scancode code,bool down,bool repeat=false){
        SDL_Event e{};
        e.type=down?SDL_KEYDOWN:SDL_KEYUP;
        e.key.keysym.scancode=code;
        e.key.repeat=repeat;
        if(controls.event(e))dispatch(controls.held());
    };
    auto pad=[&](SDL_GameControllerButton button,bool down){
        SDL_Event e{};
        e.type=down?SDL_CONTROLLERBUTTONDOWN:SDL_CONTROLLERBUTTONUP;
        e.cbutton.button=button;
        if(controls.event(e))dispatch(controls.held());
    };
    auto tap=[&](SDL_Scancode code){key(code,true);key(code,false);};
    auto click=[&](SDL_GameControllerButton button){pad(button,true);pad(button,false);};

    // No frame sampling between these events. Each press must survive its release.
    tap(SDL_SCANCODE_F9);
    tap(SDL_SCANCODE_DOWN);
    require(menu.open()&&menu.selected()==1,"fast keyboard navigation");
    extra_life_score_interval=100;
    tap(SDL_SCANCODE_LEFT);
    require(extra_life_score_interval==50,"left");
    tap(SDL_SCANCODE_RIGHT);
    require(extra_life_score_interval==100,"right");
    tap(SDL_SCANCODE_KP_ENTER);
    tap(SDL_SCANCODE_SELECT);
    require(extra_life_score_interval==20,"keypad enter and Android DPAD_CENTER");
    tap(SDL_SCANCODE_UP);
    key(SDL_SCANCODE_RETURN,true);
    key(SDL_SCANCODE_RETURN,true,true);
    pad(SDL_CONTROLLER_BUTTON_A,true);
    key(SDL_SCANCODE_RETURN,false);
    require(progress.stages==1&&controls.held().accept,"held aliases must not double-confirm");
    pad(SDL_CONTROLLER_BUTTON_A,false);
    click(SDL_CONTROLLER_BUTTON_A);
    require(progress.stages==7,"second confirmation");
    key(SDL_SCANCODE_AC_BACK,true);
    require(!menu.open()&&menu.blocking(),"Android Back");
    key(SDL_SCANCODE_AC_BACK,false);
    click(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
    click(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    click(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    require(menu.selected()==1&&extra_life_score_interval==50,"controller down/right");
    click(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    click(SDL_CONTROLLER_BUTTON_DPAD_UP);
    require(menu.selected()==0&&extra_life_score_interval==20,"controller up/left");
    click(SDL_CONTROLLER_BUTTON_BACK);
    require(!menu.open(),"controller Back");

    std::array<Uint8,SDL_NUM_SCANCODES> keys{};
    auto sample=[&](bool shoulder=false,int stick=0) {
        dispatch(controls.sample(keys.data(),[&](auto b){return shoulder&&b==SDL_CONTROLLER_BUTTON_LEFTSHOULDER;},
                                     [&](auto a){return a==SDL_CONTROLLER_AXIS_LEFTY?stick:0;}));
    };
    sample(true);
    sample(true,19000);
    sample(true,19000);
    require(menu.open()&&menu.selected()==1,"held stick and shoulder");
    sample();
    keys[SDL_SCANCODE_RETURN]=1;
    sample();
    sample();
    require(extra_life_score_interval==50,"held Enter repeated");
    click(SDL_CONTROLLER_BUTTON_B);
    sample();
    require(!menu.open()&&menu.blocking(),"held Enter passed through after B");
    keys[SDL_SCANCODE_RETURN]=0;
    sample();
    require(!menu.blocking(),"release after closing");
    require(menu.touch_down(48,435,854,480,true),"Shiro hit");
    sample();
    require(menu.open(),"touch open");
    tap(SDL_SCANCODE_ESCAPE);
    require(!menu.open(),"Escape");
    std::cout<<"SDL cheat controls passed\n";
}
