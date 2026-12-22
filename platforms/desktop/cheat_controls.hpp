#pragma once
#include "game/cheat_menu.hpp"
#include <SDL_events.h>

namespace shin::desktop {

// SDL's Android keyboard backend maps DPAD_CENTER to SELECT and Back to
// AC_BACK. The controller backend reports those same buttons as A and BACK.
class CheatControls {
    struct Binding {
        SDL_Scancode key;
        SDL_GameControllerButton button;
        bool CheatInput::*action;
        bool keyboard=false, gamepad=false;
    };
    Binding bindings_[10]{
        {SDL_SCANCODE_F9,       SDL_CONTROLLER_BUTTON_LEFTSHOULDER, &CheatInput::toggle},
        {SDL_SCANCODE_UP,       SDL_CONTROLLER_BUTTON_DPAD_UP,      &CheatInput::up},
        {SDL_SCANCODE_DOWN,     SDL_CONTROLLER_BUTTON_DPAD_DOWN,    &CheatInput::down},
        {SDL_SCANCODE_LEFT,     SDL_CONTROLLER_BUTTON_DPAD_LEFT,    &CheatInput::left},
        {SDL_SCANCODE_RIGHT,    SDL_CONTROLLER_BUTTON_DPAD_RIGHT,   &CheatInput::right},
        {SDL_SCANCODE_RETURN,   SDL_CONTROLLER_BUTTON_A,            &CheatInput::accept},
        {SDL_SCANCODE_KP_ENTER, SDL_CONTROLLER_BUTTON_INVALID,      &CheatInput::accept},
        {SDL_SCANCODE_SELECT,   SDL_CONTROLLER_BUTTON_INVALID,      &CheatInput::accept},
        {SDL_SCANCODE_ESCAPE,   SDL_CONTROLLER_BUTTON_B,            &CheatInput::back},
        {SDL_SCANCODE_AC_BACK,  SDL_CONTROLLER_BUTTON_BACK,         &CheatInput::back},
    };
    int x_=0,y_=0;

public:
    bool event(const SDL_Event& e) {
        if(e.type==SDL_KEYDOWN || e.type==SDL_KEYUP) {
            if(e.type==SDL_KEYDOWN && e.key.repeat)return false;
            for(auto& b:bindings_)if(e.key.keysym.scancode==b.key) {
                b.keyboard=e.type==SDL_KEYDOWN;
                return true;
            }
        } else if(e.type==SDL_CONTROLLERBUTTONDOWN || e.type==SDL_CONTROLLERBUTTONUP) {
            for(auto& b:bindings_)if(e.cbutton.button==b.button) {
                b.gamepad=e.type==SDL_CONTROLLERBUTTONDOWN;
                return true;
            }
        }
        return false;
    }

    CheatInput held() const {
        CheatInput input{};
        input.up=y_<-16000;
        input.down=y_>16000;
        input.left=x_<-16000;
        input.right=x_>16000;
        for(const auto& b:bindings_)if(b.keyboard||b.gamepad)input.*b.action=true;
        return input;
    }

    // Reconcile missed releases on focus changes and controller disconnects.
    template<class Button,class Axis>
    CheatInput sample(const Uint8* keys,Button button,Axis axis) {
        for(auto& b:bindings_) {
            b.keyboard=keys[b.key]!=0;
            b.gamepad=b.button!=SDL_CONTROLLER_BUTTON_INVALID && button(b.button);
        }
        x_=axis(SDL_CONTROLLER_AXIS_LEFTX);
        y_=axis(SDL_CONTROLLER_AXIS_LEFTY);
        return held();
    }
};

} // namespace shin::desktop
