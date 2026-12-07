#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <iostream>
int main() {
    alignas(RE::Actor) std::byte storage[sizeof(RE::Actor)+1024]{};
    auto* actor=reinterpret_cast<RE::Actor*>(storage);
    for(const auto v:{REL::Version{1,5,97,0},REL::Version{1,6,1170,0},REL::Version{1,6,1179,0},REL::Version{1,7,99,0},REL::Version{1,7,104,0}}) {
        if(!REL::Module::mock(v)) return 1;
        const bool ae=v>=REL::Version{1,6,0,0};
        if(REL::Module::IsAE()!=ae || REL::RelocationID(11,22).id()!=(ae?22:11)) return 2;
        if(reinterpret_cast<std::uintptr_t>(actor->AsActorState())-reinterpret_cast<std::uintptr_t>(actor)!=(ae?0xC0:0xB8)) return 3;
        std::cout<<v.string()<<" CommonLib runtime routing passed\n";
    }
    REL::Module::reset();
}
