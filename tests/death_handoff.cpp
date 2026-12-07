#include "DeathHandoff.h"
#include <cstdlib>
#include <string_view>
void check(bool ok) { if (!ok) std::abort(); }
struct Actor {};
struct FakeAPI {
    Actor* expected;
    bool lipActive=true, stopped=false;
    int faceWrites=0, claims=0;
    void claim(Actor* actor,float seconds,const char* owner) {
        check(actor==expected && seconds>0 && seconds<=30);
        check(std::string_view(owner)=="own.channel");
        lipActive=false; ++claims;
    }
    void stopChannel(const char* channel) {
        check(std::string_view(channel)=="own.channel");
        // Model a normal stop's fade/reset if the handoff was not done first.
        if(lipActive) ++faceWrites;
        stopped=true;
    }
};
int main() {
    Actor player;
    FakeAPI api{&player};
    HandOffDeathMouth(api,&player,"own.channel");
    check(api.stopped && !api.lipActive && api.faceWrites==0 && api.claims==1);
    // Skyrim can send both dying and dead notifications.
    HandOffDeathMouth(api,&player,"own.channel");
    check(api.faceWrites==0 && api.claims==2);
}
