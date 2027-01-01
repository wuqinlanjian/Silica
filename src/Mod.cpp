#define LL_MEMORY_OPERATORS
#include "ll/api/memory/MemoryOperators.h"
#include "ll/api/mod/Mod.h"

#include "ImagePackRoot.h"

extern "C" {
__declspec(dllexport) bool ll_mod_load(ll::mod::Mod& self) {
    silica::imagepack::SetPackRoot(self.getModDir());
    return true;
}

__declspec(dllexport) bool ll_mod_enable(ll::mod::Mod&) { return true; }
__declspec(dllexport) bool ll_mod_disable(ll::mod::Mod&) { return true; }
__declspec(dllexport) bool ll_mod_unload(ll::mod::Mod&) { return true; }
}
