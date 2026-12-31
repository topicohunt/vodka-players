#ifndef VP_RUNTIME_H
#define VP_RUNTIME_H
#include <wchar.h>

/* Setup and the installed manager must pick the same core. Never guess in
   mixed installations, even after an in-place launcher update. */
typedef enum { VP_UNKNOWN, VP_ORIGINAL, VP_CONTINUED } Runtime;
#define VP_CORE L"vodka.exe"
#define VP_FORK_CORE L"vodka-continued.exe"
#define VP_LAUNCHER L"vodka-launcher.exe"
#define VP_FORK_LAUNCHER L"vodka-continued-launcher.exe"

static inline Runtime runtime_for(int original, int continued){
    if(!!original==!!continued)return VP_UNKNOWN;
    return continued?VP_CONTINUED:VP_ORIGINAL;
}
static inline const wchar_t *core_name(Runtime r){
    return r==VP_CONTINUED?VP_FORK_CORE:VP_CORE;
}
static inline const wchar_t *launcher_name(Runtime r){
    return r==VP_CONTINUED?VP_FORK_LAUNCHER:VP_LAUNCHER;
}
static inline int core_leaf(const wchar_t *s){
    return !_wcsicmp(s,VP_CORE)||!_wcsicmp(s,VP_FORK_CORE);
}
#endif
