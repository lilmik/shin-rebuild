#include "../src/game/cheat_effects.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace shin;
void check(bool success, const char* message) {
    if (!success) throw std::runtime_error(message);
}

void score_rules(AssetStore& assets, LevelRuntime& level) {
    level.original_sound=[](unsigned){return 1;};
    auto& p=level.player;
    for (int interval : {5,20,50,100}) {
        p.at(0x70)=interval-1;
        p.at(0x8c)=5;
        check(set_cheat_life_interval(interval), "rejecting valid interval");
        check(p.at(0x8c)==5 && p.at(0x70)==interval-1, "retroactive life award");
        game::EntityPayload pickup;
        pickup.kind=0x50;
        game::respond_player_object(p,pickup,level);
        check(p.at(0x70)==interval && p.at(0x8c)==6, "missed pickup award");
    }
    for (int bad : {-5,0,1,10,99,101})
        check(!set_cheat_life_interval(bad) && extra_life_score_interval==100,
              "invalid interval changed rules");

    // One multi-target attack can cross several bonus thresholds at once.
    set_cheat_life_interval(5);
    Level1Abilities attack(assets);
    p.at(0x70)=4;p.at(0x8c)=5;p.at(0xdc)=1;
    attack.damage=[](const game::CollisionRect&,int,int){return 11;};
    check(attack.activate(7,p,0,0), "could not start attack");
    IndexedSurface frame(640,480);
    attack.tick(0,0,frame);
    check(p.at(0x70)==15 && p.at(0x8c)==8, "missed multi-target awards");
    set_cheat_life_interval(100);
}

void inventory(LevelRuntime& level) {
    auto before=level.player.words;
    check(grant_cheat_weapons(level) && grant_cheat_weapons(level), "weapon grant failed");
    for (unsigned offset=0xc8; offset<=0xe4; offset+=4) before[offset/4]+=6;
    check(level.player.words==before, "weapon grant changed unrelated fields");
    level.player.at(0xe4)=std::numeric_limits<int>::max()-1;
    before=level.player.words;
    check(!grant_cheat_weapons(level) && level.player.words==before, "partial or overflowing grant");
    level.player.at(0xe4)=0;
}

void large_counts(AssetStore& assets) {
    PlayerPayload p;
    initialize_player_payload(p,0,0);
    p.at(0x8c)=123;
    CompanionHud hud;
    IndexedSurface surface(640,480),expected(640,480);
    hud.tick(p,0,0,assets,surface,{});
    expected.blit(assets.image("siro0.app"),10,400);
    expected.blit(assets.image("life.app"),110,420);
    expected.blit(assets.image("1.app"),160,420);
    expected.blit(assets.image("2.app"),192,420);
    expected.blit(assets.image("3.app"),224,420);
    check(surface.pixels==expected.pixels, "large life count missing");
    p.at(0xe4)=std::numeric_limits<int>::max();
    PauseInventory inventory(0);
    check(!inventory.tick(InputState{},p,assets,surface), "large inventory closed early");
}

void rooster_jump(AssetStore& assets,const char* path,bool running) {
    LevelRuntime normal(assets,path,0),rooster(assets,path,0);
    InputState keys;
    IndexedSurface frame(640,480);
    keys.message(running?0x100:0x101,39);
    auto tick=[&](bool jump){
        keys.message(jump?0x100:0x101,38);
        normal.tick(keys,frame);
        rooster.tick(keys,frame);
    };
    for(int n=0;n<340;++n)tick(false);
    check(transform_cheat_player(rooster,CheatForm::Rooster),"rooster jump setup");
    for(int n=0;n<10;++n)tick(false);
    auto& p=rooster.player;
    check(p.at(0x5c)==(running?9:7),"rooster not on ground");
    const int floor=p.at(12);
    int peak=floor;
    for(int n=0;n<40;++n){
        tick(true);
        if(n<16)check(normal.player.at(12)==p.at(12),"rooster takeoff diverged");
        peak=std::min(peak,p.at(12));
    }
    check(floor-peak==105 && p.at(12)==floor,"held jump shortened or repeated");
    if(!running){
        tick(false);
        tick(true);
        check(p.at(0x58)==-14,"second ground jump");
        for(int n=0;n<15;++n)tick(false);
        tick(true);
        check(p.at(0x58)==-7,"airborne jump should flap");
        tick(true);
        check(p.at(0x58)==-6,"held flap repeated");
        keys.message(0x100,32);
        tick(true);
        check(p.at(0x58)==-7,"Space must remain independent");
    }
    std::cout<<(running?"Running":"Standing")<<" rooster jump height: "<<floor-peak<<" px\n";
}

void forms(AssetStore& assets, const char* path) {
    IndexedSurface frame(640,480);
    for (int stage=0; stage<7; ++stage) {
        LevelRuntime level(assets,path,stage);
        level.original_sound=[](unsigned){return 1;};
        const auto initial=level.player.words;
        if (stage==2 || stage==3) {
            check(!can_transform_cheat_player(level), "flight menu enabled at spawn");
            for (auto form : {CheatForm::Rooster,CheatForm::Cockroach})
                check(!transform_cheat_player(level,form) && level.player.words==initial,
                      "flight spawn overwritten");
            level.tick(InputState{},frame);
            const auto in_flight=level.player.words;
            check(level.player.at(0x5c)==(stage==2?0x12:0x1a), "wrong flight motion");
            for (auto form : {CheatForm::Rooster,CheatForm::Cockroach})
                check(!transform_cheat_player(level,form) && level.player.words==in_flight,
                      "flight pose overwritten");
            continue;
        }
        auto& p=level.player;
        p.at(0x1c)=3;p.at(0x20)=7;
        check(transform_cheat_player(level,CheatForm::Rooster), "rooster unavailable");
        check(p.at(0x5c)==7 && p.at(0x1c)==0 && p.at(0x20)==0 &&
              player_image_index(p.at(0x18),0)==12, "wrong rooster animation");
        check(transform_cheat_player(level,CheatForm::Cockroach), "cockroach unavailable");
        check(p.at(0x5c)==12 && player_image_index(p.at(0x18),0)==22,
              "wrong cockroach animation");
        check(p.at(8)==initial[2] && p.at(12)==initial[3], "teleport after transformation");
        // No form-specific fields should be passed on when hosts transfer
        // stats and attack inventory to the next stage.
        for (unsigned offset=0x70; offset<=0xfc; offset+=4)
            if (offset<=0x84 || offset==0x8c || offset>=0xc8)
                check(p.at(offset)==initial[offset/4], "transformation leaked to next stage");
        p.at(0x5c)=4;
        check(!transform_cheat_player(level,CheatForm::Rooster) && p.at(0x5c)==4,
              "damage animation interrupted");
        p.at(0x5c)=0;
        game::EntityPayload game;
        level.call(0x43d120,p,game,{});
        check(level.subgame_active() && !can_transform_cheat_player(level) &&
              !grant_cheat_weapons(level), "cheats changed a minigame");
    }
}
}

int main(int argc,char** argv) {
    if (argc!=2) return 1;
    shin::AssetStore assets(argv[1]);
    shin::LevelRuntime level(assets,argv[1],0);
    score_rules(assets,level);
    inventory(level);
    large_counts(assets);
    rooster_jump(assets,argv[1],false);
    rooster_jump(assets,argv[1],true);
    forms(assets,argv[1]);
    std::cout<<"Cheat life rules, attack inventory and stage-specific forms passed\n";
}
