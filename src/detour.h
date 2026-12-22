// In-memory detour of an engine function: its first `len` bytes (whole instructions, none of them
// position dependent, at least 14) are replaced by a jump to `hook`; the returned trampoline runs those
// bytes and continues in the original, so the hook can still call it. Nothing on disk changes, and the
// caller checks the function's bytes against a known signature first, so an unknown build is left alone.
#pragma once
#include <windows.h>
#include <string.h>

// One entry of an engine object's function table, replaced only when it holds what is expected there.
inline bool patch_slot(void **slot, void *expect, void *hook)
{
    if (*slot != expect) return false;
    DWORD old;
    if (!VirtualProtect(slot, 8, PAGE_READWRITE, &old)) return false;
    *slot = hook;
    VirtualProtect(slot, 8, old, &old);
    return true;
}

// The function `name` of `dll` in a loaded module's import table, replaced by `hook`. *real is the one that was there: it is
// set before the hook can be called. False: that module does not import it by name.
inline bool patch_import(const char *module, const char *dll, const char *name, void *hook, void **real)
{
    char *base = (char *)GetModuleHandleA(module);
    if (!base) return false;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY &imp = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!imp.VirtualAddress) return false;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + imp.VirtualAddress); d->Name; d++) {
        if (_stricmp(base + d->Name, dll) || !d->OriginalFirstThunk) continue;
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)(base + d->OriginalFirstThunk), *slots = (IMAGE_THUNK_DATA *)(base + d->FirstThunk);
        for (; names->u1.AddressOfData; names++, slots++) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            if (strcmp(((IMAGE_IMPORT_BY_NAME *)(base + names->u1.AddressOfData))->Name, name)) continue;
            DWORD old;
            if (!VirtualProtect(&slots->u1.Function, 8, PAGE_READWRITE, &old)) return false;
            *real = (void *)slots->u1.Function;
            slots->u1.Function = (ULONGLONG)hook;
            VirtualProtect(&slots->u1.Function, 8, old, &old);
            return true;
        }
    }
    return false;
}

inline void *install_detour(void *target, size_t len, void *hook)
{
    if (len < 14 || len > 32) return 0;
    unsigned char *fn = (unsigned char *)target;
    unsigned char *tramp = (unsigned char *)VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tramp) return 0;
    static const unsigned char jmp[6] = { 0xff, 0x25, 0, 0, 0, 0 };     // jmp [rip+0], address follows
    void *back = fn + len;
    memcpy(tramp, fn, len);
    memcpy(tramp + len, jmp, 6);
    memcpy(tramp + len + 6, &back, 8);
    DWORD old;
    if (!VirtualProtect(fn, len, PAGE_EXECUTE_READWRITE, &old)) { VirtualFree(tramp, 0, MEM_RELEASE); return 0; }
    unsigned char patch[32];
    memset(patch, 0x90, sizeof patch);
    memcpy(patch, jmp, 6);
    memcpy(patch + 6, &hook, 8);
    memcpy(fn, patch, len);
    VirtualProtect(fn, len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), fn, len);
    FlushInstructionCache(GetCurrentProcess(), tramp, 64);
    return tramp;
}
