#pragma once
#include "cheat_effects.hpp"
#include "progress_save.hpp"
#include "stage_select.hpp"
#include "../graphics/cheat_panel.hpp"

namespace shin {
struct CheatInput {
    bool toggle=false, up=false, down=false, left=false, right=false, accept=false, back=false;
    bool held() const { return toggle || up || down || left || right || accept || back; }
};

class CheatMenu {
    static constexpr int back_row=5;
    CheatInput previous_{};
    CheatPanel panel_;
    IndexedSurface preview_;
    CheatPanel::Layer layer_;
    float scale_=0;
    bool open_=false, drain_=false, dirty_=false;
    unsigned began_=0, paused_=0;
    int tap_=-1, choice_=-1;

    int next_row(int direction) const {
        constexpr int count=back_row+1;
        int row=panel_.selected;
        do {
            row=(row+direction+count)%count;
        } while ((row==2 && !panel_.weapons) || ((row==3 || row==4) && !panel_.forms));
        return row;
    }

    void close() {
        open_=false;
        drain_=true;
        preview_=IndexedSurface{};
        layer_=CheatPanel::Layer{};
    }

public:
    bool open() const { return open_; }
    bool blocking() const { return open_ || drain_; }
    unsigned game_time(unsigned now) const { return (blocking()?began_:now)-paused_; }
    int selected() const { return panel_.selected; }

    // Coordinates relative to the rendered game, not the physical screen.
    // Consume only new contacts. Sliding a thumb off the D-pad cannot open it.
    bool touch_down(float x,float y,int w,int h,bool available) {
        if(drain_)return true;
        if(!open_){
            if(!available || x<0 || y<0 || x>=94 || y<h-90 || y>=h)return false;
            tap_=back_row;
            return true;
        }
        if(tap_<0)tap_=panel_.hit(x,y,w,h,choice_);
        return true;
    }

    // Return true only when unlocking changed the save. Hosts own persistence
    // so fresh/debug sessions and console save paths retain their usual rules.
    bool update(CheatInput keys,bool available,LevelRuntime* level,ProgressSave& progress,
                StageSelect* selection,unsigned now){
        const auto prev=previous_;
        previous_=keys;
        const int tap=tap_,choice=choice_;
        tap_=choice_=-1;
        if(drain_){
            drain_=keys.held();
            if(!drain_)paused_+=now-began_;
            return false;
        }
        const bool toggle=(keys.toggle&&!prev.toggle)||tap==back_row;
        if(!open_){
            if(!available || !toggle)return false;
            open_=dirty_=true;
            began_=now;
            panel_=CheatPanel{};
            panel_.unlocked=progress.stages>=7 && std::all_of(progress.bonus.begin(),progress.bonus.end(),[](bool b){return b;});
            panel_.interval=extra_life_score_interval;
            panel_.weapons=level && can_grant_cheat_weapons(*level);
            panel_.forms=level && can_transform_cheat_player(*level);
            panel_.in_level=level!=nullptr;
            panel_.special=level && (level->stage_index()==2 || level->stage_index()==3);
            return false;
        }
        if(!available || toggle || (keys.back&&!prev.back)){
            close();
            return false;
        }
        // A direct tap takes precedence over a simultaneous directional edge.
        // Tapping a locked row can still reveal its explanation.
        const int move=tap>=0?0:int(keys.down&&!prev.down)-int(keys.up&&!prev.up);
        const int step=tap>=0?0:int(keys.right&&!prev.right)-int(keys.left&&!prev.left);
        const bool accept=(keys.accept&&!prev.accept)||tap>=0;
        if(!move && !accept && !step)return false;
        dirty_=true;
        if(move || (tap>=0 && tap!=panel_.selected)){
            panel_.selected=tap>=0?tap:next_row(move);
            panel_.confirm=false;
            panel_.added=0;
            panel_.failed=false;
            if(tap<0)return false;
        }
        if(panel_.selected==1 && (step||accept)){
            const auto& values=CheatPanel::values;
            auto it=std::find(values.begin(),values.end(),panel_.interval);
            const int pos=it==values.end()?(step<0?0:3):int(it-values.begin());
            const int idx=choice>=0?choice:(pos+(step<0?3:1))%4;
            if(set_cheat_life_interval(values[idx]))panel_.interval=values[idx];
            return false;
        }
        if(!accept)return false;
        if(panel_.selected==back_row){
            close();
            return false;
        }
        if(panel_.selected==0){
            if(panel_.unlocked)return false;
            if(!panel_.confirm){panel_.confirm=true;return false;}
            progress.stages=7;
            progress.bonus.fill(true);
            if(selection)*selection=StageSelect(progress.stages,progress.bonus);
            panel_.unlocked=true;
            panel_.confirm=false;
            return true;
        }
        if(!level)return false;
        if(panel_.selected==2 && panel_.weapons){
            if(grant_cheat_weapons(*level))panel_.added+=3;
            else panel_.failed=true;
        }
        if((panel_.selected==3 || panel_.selected==4) && panel_.forms){
            if(transform_cheat_player(*level,panel_.selected==3?CheatForm::Rooster:CheatForm::Cockroach))close();
            else panel_.failed=true;
        }
        return false;
    }

    struct Presentation {
        const IndexedSurface& background;
        const CheatPanel::Layer& panel;
        bool upload;
    };
    Presentation layers(const IndexedSurface& frame,const std::array<uint32_t,256>& palette,float scale){
        if(!open_)return {frame,layer_,false};
        const bool changed=dirty_ || scale_!=scale || preview_.width!=frame.width || preview_.height!=frame.height;
        if(changed){
            scale_=scale;
            if(scale<=0)layer_=CheatPanel::Layer{};
            panel_.render(preview_,frame,palette,scale>0?&layer_:nullptr,scale);
            dirty_=false;
        }
        return {preview_,layer_,changed};
    }
    const IndexedSurface& display(const IndexedSurface& frame,const std::array<uint32_t,256>& palette){
        return layers(frame,palette,0).background;
    }
};
} // namespace shin
