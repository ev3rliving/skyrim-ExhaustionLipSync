#include "RuntimeSupport.h"
#include "HookValidation.h"
#include <array>
#include <cstdio>
void target() {}
int main() {
    using namespace Exhaustion;
    for(auto v:{Runtime::Pack(1,5,97),Runtime::Pack(1,6,1170),Runtime::Pack(1,6,1179),Runtime::Pack(1,7,99),Runtime::Pack(1,7,104)})
        if(!Runtime::Supported(v)) return 1;
    for(auto v:{Runtime::Pack(1,4,15),Runtime::Pack(1,7,105),Runtime::Pack(2,0,0)})
        if(Runtime::Supported(v)) return 2;
    std::array<std::uintptr_t,24> table{};
    table.fill(reinterpret_cast<std::uintptr_t>(&target));
    auto* vptr=table.data()+1;
    if(!Validation::NativeDispatchObject(&vptr)) return 3;
    table[23]=0;
    if(Validation::NativeDispatchObject(&vptr)) return 4;
    table[23]=reinterpret_cast<std::uintptr_t>(&table);
    if(Validation::NativeDispatchObject(&vptr)) return 5;
    vptr=nullptr;
    if(Validation::NativeDispatchObject(&vptr) || Validation::NativeDispatchObject(nullptr)) return 6;
    auto* page=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!page) return 7;
    table[23]=reinterpret_cast<std::uintptr_t>(&target);
    *static_cast<std::uintptr_t**>(page)=table.data()+1;
    if(!Validation::NativeDispatchObject(page)) return 8;
    DWORD old{};
    if(!VirtualProtect(page,4096,PAGE_READONLY,&old)) return 9;
    if(Validation::NativeDispatchObject(page)) return 10;
    VirtualFree(page,0,MEM_RELEASE);
    std::puts("PASS runtime allowlist, native dispatch table and writable object validation");
}
