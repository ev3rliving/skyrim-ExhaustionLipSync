#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <Windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <filesystem>
#include <mutex>
#include <random>
#include "Handles.h"
#include "DeathHandoff.h"
#include "RuntimeSupport.h"
#include "HookValidation.h"

namespace {

constexpr char channel[]="ExhaustionLipSync.Player";
using VM=RE::BSScript::Internal::VirtualMachine;
using Var=RE::BSScript::Variable;
using Frame=RE::BSScript::StackFrame;
using Fn=RE::BSScript::IFunction;
using Dispatch=bool(*)(const Fn*,Var&,VM&,RE::VMStackID,Var&,const Frame&);
struct Hook {
    RE::BSTSmartPointer<Fn> object;
    // RTTI locator at [-1], followed by NativeFunctionBase's 23 virtual slots.
    std::array<std::uintptr_t,24> table{};
    Dispatch original{};
    static bool accessible(Fn* fn) { return Exhaustion::Validation::NativeDispatchObject(fn); }
    void prepare(Fn* fn, Dispatch thunk) {
        object.reset(fn);
        auto old=*reinterpret_cast<std::uintptr_t**>(fn);
        std::copy_n(old-1,table.size(),table.data());
        original=reinterpret_cast<Dispatch>(old[0x16]);
        table[0x17]=reinterpret_cast<std::uintptr_t>(thunk);
    }
    void install() {
        // Per-object vtable: other native functions sharing this class are untouched.
        InterlockedExchangePointer(reinterpret_cast<void* volatile*>(object.get()), table.data()+1);
    }
};
Hook playHook,volumeHook,stopHook;
RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> soundType;
struct API {
    std::uint32_t (*version)(){};
    std::int32_t (*play)(const char*,RE::Actor*,float,const char*,const char*){};
    bool (*playing)(std::int32_t){};
    bool (*stop)(std::int32_t){};
    void (*volume)(std::int32_t,float){};
    void (*stopChannel)(const char*){};
    bool (*busy)(RE::Actor*){};
    void (*claim)(RE::Actor*,float,const char*){};
    bool load() {
        auto dll=GetModuleHandleW(L"AudioUtil.dll");
        if (!dll) return false;
#define EXPORT(field,name) field=reinterpret_cast<decltype(field)>(GetProcAddress(dll,"AudioUtil_" name))
        EXPORT(version,"GetInterfaceVersion");
        EXPORT(play,"PlayFileWithLipSync");
        EXPORT(playing,"IsHandlePlaying");
        EXPORT(stop,"StopHandle");
        EXPORT(volume,"SetHandleVolume");
        EXPORT(stopChannel,"StopChannel");
        EXPORT(busy,"IsMouthBusy");
        EXPORT(claim,"ClaimMouth");
#undef EXPORT
        return version && version()>=10300 && play && playing && stop && volume && stopChannel && busy && claim;
    }
} api;
bool enabled=true,observe=false,yieldMouth=true,verbose=true;
bool installed=false;
std::atomic_bool ready{false};
RE::TESSound* female{};
RE::TESSound* male{};
RE::TESGlobal* volumeGlobal{};
Handles handles;
std::mutex gate;
std::mt19937 randomEngine{std::random_device{}()};

void settings() {
    const auto path=std::filesystem::absolute("Data/SKSE/Plugins/ExhaustionLipSync.ini").wstring();
    enabled=GetPrivateProfileIntW(L"Main",L"Enabled",1,path.c_str())!=0;
    observe=GetPrivateProfileIntW(L"Main",L"ObserveOnly",0,path.c_str())!=0;
    yieldMouth=GetPrivateProfileIntW(L"Main",L"YieldWhenMouthBusy",1,path.c_str())!=0;
    verbose=GetPrivateProfileIntW(L"Main",L"Verbose",1,path.c_str())!=0;
}

bool play(const Fn* self,Var& base,VM& vm,RE::VMStackID stack,Var& result,const Frame& frame) {
    auto sound=base.Unpack<RE::TESSound*>();
    if (sound!=female && sound!=male) return playHook.original(self,base,vm,stack,result,frame);
    auto target=frame.GetStackFrameVariable(0,frame.GetPageForFrame()).Unpack<RE::TESObjectREFR*>();
    auto player=RE::PlayerCharacter::GetSingleton();
    if (!player || target!=player) return playHook.original(self,base,vm,stack,result,frame);
    if (verbose) spdlog::info("Exhaustion breath marker={:08X}, combat={}, observe={}",sound->GetFormID(),player->IsInCombat(),observe);
    if (observe) return playHook.original(self,base,vm,stack,result,frame);
    std::unique_lock lock(gate);
    if (player->IsDead()) { HandOffDeathMouth(api,player,channel); handles.clear(); result.SetSInt(Handles::skipped); return true; }
    if (!ready) { result.SetSInt(Handles::skipped); return true; }
    handles.prune([](int h){return api.playing(h);});
    if (yieldMouth && api.busy(player)) {
        if (verbose) spdlog::info("Breath skipped: mouth busy");
        result.SetSInt(Handles::skipped); return true;
    }
    const bool isMale=sound==male;
    const int index=std::uniform_int_distribution<int>(1,isMale?6:5)(randomEngine);
    const auto path=std::format("Sound\\FX\\ExhaustionLipSync\\breath_{}_{}.wav",isMale?'m':'f',index);
    // Use Exhaustion's volume immediately, before its following SetInstanceVolume.
    const float volume=std::clamp(volumeGlobal->value,0.0F,1.0F);
    const int audio=api.play(path.c_str(),player,volume,"ExhaustionLipSync",channel);
    if (audio<=0) {
        spdlog::warn("AudioUtil declined {}; using original Exhaustion audio",path);
        lock.unlock();
        return playHook.original(self,base,vm,stack,result,frame);
    }
    const auto token=handles.add(audio);
    if (!token) { api.stop(audio); result.SetSInt(Handles::skipped); return true; }
    result.SetSInt(*token);
    if (verbose) spdlog::info("Routed {} audio={} token={} volume={}",path,audio,*token,volume);
    return true;
}
bool setVolume(const Fn* self,Var& base,VM& vm,RE::VMStackID stack,Var& result,const Frame& frame) {
    const auto page=frame.GetPageForFrame();
    const auto token=frame.GetStackFrameVariable(0,page).GetSInt();
    std::unique_lock lock(gate);
    if (!handles.owns(token)) { lock.unlock(); return volumeHook.original(self,base,vm,stack,result,frame); }
    if (auto audio=handles.get(token); audio && ready) {
        auto value=frame.GetStackFrameVariable(1,page).GetFloat();
        if (std::isfinite(value)) api.volume(audio,std::clamp(value,0.0F,1.0F));
    }
    result.SetNone(); return true;
}
bool stop(const Fn* self,Var& base,VM& vm,RE::VMStackID stack,Var& result,const Frame& frame) {
    const auto token=frame.GetStackFrameVariable(0,frame.GetPageForFrame()).GetSInt();
    std::unique_lock lock(gate);
    if (!handles.owns(token)) { lock.unlock(); return stopHook.original(self,base,vm,stack,result,frame); }
    if (auto audio=handles.get(token); audio && ready) api.stop(audio);
    result.SetNone(); return true;
}
Fn* find(const char* name,bool global) {
    if (global) {
        auto list=soundType->GetGlobalFuncIter();
        for (std::uint32_t i=0;i<soundType->GetNumGlobalFuncs();++i)
            if (list[i].func && list[i].func->GetName()==name) return list[i].func.get();
    } else {
        auto list=soundType->GetMemberFuncIter();
        for (std::uint32_t i=0;i<soundType->GetNumMemberFuncs();++i)
            if (list[i].func && list[i].func->GetName()==name) return list[i].func.get();
    }
    return nullptr;
}
bool validate(Fn* fn,bool global,RE::BSScript::TypeInfo::RawType result,std::initializer_list<RE::BSScript::TypeInfo::RawType> args) {
    if (!Hook::accessible(fn) || !fn->GetIsNative() || fn->GetIsStatic()!=global || fn->GetParamCount()!=args.size() || fn->GetReturnType().GetRawType()!=result) return false;
    std::uint32_t i=0;
    for (auto expected:args) {
        RE::BSFixedString name; RE::BSScript::TypeInfo type;
        fn->GetParam(i++,name,type);
        if (type.GetUnmangledRawType()!=expected) return false;
    }
    return true;
}
void reset(bool resume) {
    std::scoped_lock lock(gate);
    ready=false;
    if (installed && !observe) api.stopChannel(channel);
    handles.clear();
    ready=resume && installed;
}
class DeathSink final:public RE::BSTEventSink<RE::TESDeathEvent> {
    RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent* event,RE::BSTEventSource<RE::TESDeathEvent>*) override {
        if (event && event->actorDying && event->actorDying.get()==RE::PlayerCharacter::GetSingleton()) {
            std::scoped_lock lock(gate);
            if (installed && !observe) {
                HandOffDeathMouth(api,RE::PlayerCharacter::GetSingleton(),channel);
                spdlog::info("Death mouth handed off without facial reset; own audio stopped");
            }
            handles.clear();
        }
        return RE::BSEventNotifyControl::kContinue;
    }
} deathSink;
void install() {
    if (installed) return;
    if (!enabled) { spdlog::info("Adapter disabled by INI; Exhaustion unchanged"); return; }
    spdlog::info("Checking AudioUtil, Exhaustion forms, audio files and Sound native interfaces");
    if (!api.load()) { spdlog::error("AudioUtil C API >=10300 unavailable; Exhaustion unchanged"); return; }
    auto data=RE::TESDataHandler::GetSingleton();
    if (!data) { spdlog::warn("Data handler not ready; will retry after loading"); return; }
    female=data->LookupForm<RE::TESSound>(0xD6C,"Exhaustion.esp");
    male=data->LookupForm<RE::TESSound>(0xD6D,"Exhaustion.esp");
    volumeGlobal=data->LookupForm<RE::TESGlobal>(0xD67,"Exhaustion.esp");
    if (!female || !male || !volumeGlobal) { spdlog::error("Exhaustion 4.1 forms missing; no hooks installed"); return; }
    if (!observe) {
        for (char sex: {'m','f'}) for (int i=1;i<=(sex=='m'?6:5);++i) {
            const auto path=std::format("Data/Sound/FX/ExhaustionLipSync/breath_{}_{}.wav",sex,i);
            if (!std::filesystem::exists(path)) { spdlog::error("Missing loose WAV {}; no hooks installed",path); return; }
        }
    }
    auto vm=VM::GetSingleton();
    if (!vm || !vm->GetScriptObjectType(RE::BSFixedString("Sound"),soundType) || !soundType || !soundType->IsLinked()) {
        spdlog::error("Sound native type unavailable; no hooks installed"); return;
    }
    auto p=find("Play",false), v=find("SetInstanceVolume",true), s=find("StopInstance",true);
    using T=RE::BSScript::TypeInfo::RawType;
    if (!validate(p,false,T::kInt,{T::kObject}) || !validate(v,true,T::kNone,{T::kInt,T::kFloat}) || !validate(s,true,T::kNone,{T::kInt})) {
        spdlog::error("Sound native signatures differ; no hooks installed"); return;
    }
    auto* events=RE::ScriptEventSourceHolder::GetSingleton();
    if (!events) { spdlog::warn("Death event source not ready; no hooks installed"); return; }
    spdlog::info("Validated Sound.Play, Sound.SetInstanceVolume and Sound.StopInstance: signatures, writable objects and executable dispatch tables");
    playHook.prepare(p,play); volumeHook.prepare(v,setVolume); stopHook.prepare(s,stop);
    volumeHook.install(); stopHook.install(); playHook.install();
    installed=true; ready=true;
    events->AddEventSink(&deathSink);
    spdlog::info("Installed per-function native dispatch hooks; AudioUtil API={}, observe={}",api.version(),observe);
}
void message(SKSE::MessagingInterface::Message* msg) {
    switch (msg->type) {
    case SKSE::MessagingInterface::kDataLoaded: install(); break;
    case SKSE::MessagingInterface::kPreLoadGame: reset(false); break;
    case SKSE::MessagingInterface::kPostLoadGame: if (msg->data) install(); reset(msg->data!=nullptr); break;
    case SKSE::MessagingInterface::kNewGame: install(); reset(true); break;
    default: break;
    }
}
}
extern "C" __declspec(dllexport) constinit SKSE::PluginVersionData SKSEPlugin_Version=[] {
    SKSE::PluginVersionData v;
    v.PluginVersion({1,1,0,0}); v.PluginName("ExhaustionLipSync"); v.AuthorName("Exhaustion Lip Sync add-on");
    v.UsesAddressLibrary(); v.UsesNoStructs(); v.CompatibleVersions({{1,5,97,0},{1,6,1170,0},{1,6,1179,0},{1,7,99,0},{1,7,104,0}}); return v;
}();
extern "C" __declspec(dllexport) bool SKSEPlugin_Query(const SKSE::QueryInterface* skse, SKSE::PluginInfo* info) {
    if (!skse || !info) return false;
    info->infoVersion=SKSE::PluginInfo::kVersion;
    info->name="ExhaustionLipSync";
    info->version=REL::Version{1,1,0,0}.pack();
    return !skse->IsEditor() && Exhaustion::Runtime::Supported(skse->RuntimeVersion().pack());
}
extern "C" __declspec(dllexport) bool SKSEPlugin_Load(const SKSE::LoadInterface* skse) {
    if (!skse || skse->IsEditor() || !Exhaustion::Runtime::Supported(skse->RuntimeVersion().pack())) {
        OutputDebugStringA("ExhaustionLipSync: unsupported Skyrim runtime/editor; plugin not loaded");
        return false;
    }
    try {
        if (auto dir=SKSE::log::log_directory()) {
            auto sink=std::make_shared<spdlog::sinks::basic_file_sink_mt>((*dir/"ExhaustionLipSync.log").string(),true);
            spdlog::set_default_logger(std::make_shared<spdlog::logger>("ExhaustionLipSync",sink));
            spdlog::flush_on(spdlog::level::info);
        }
        SKSE::Init(skse); settings();
        spdlog::info("ExhaustionLipSync 1.1.0 universal, runtime {}",skse->RuntimeVersion().string());
        spdlog::info("Runtime family {}; Address Library format 5 capable; dynamic SE/AE layouts", REL::Module::IsAE()?"AE":"SE");
        auto* messaging=SKSE::GetMessagingInterface();
        const bool registered=messaging && messaging->RegisterListener(message);
        if (!registered) spdlog::error("Messaging registration failed; adapter inactive");
        return registered;
    } catch (const std::exception& e) { OutputDebugStringA(e.what()); return false; }
}
