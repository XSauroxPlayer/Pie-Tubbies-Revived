/* Entry point: passes winmm to the system DLL and hooks the imports of the game's modules. */
#include "common.h"
#include <stdlib.h>
#include <string.h>

#define EXE_TIMESTAMP  0x36B1FDC5   /* Pie Tubbies.exe */
#define CNCS_TIMESTAMP 0x36B1FD76   /* cncs232.dll, the Click & Create runtime */

char g_dir[MAX_PATH];
char g_ini[MAX_PATH];

void game_path(char *out, const char *name)
{
    lstrcpynA(out, g_dir, MAX_PATH);
    lstrcpynA(out + lstrlenA(out), name, MAX_PATH - lstrlenA(out));
}

int env_int(const char *name, int def)
{
    char v[16];
    return GetEnvironmentVariableA(name, v, sizeof v) ? atoi(v) : def;
}

static IMAGE_NT_HEADERS *nt_headers(HMODULE mod)
{
    return (IMAGE_NT_HEADERS *)((BYTE *)mod + ((IMAGE_DOS_HEADER *)mod)->e_lfanew);
}

BOOL hook_iat(HMODULE mod, const char *dll, const char *fn, void *repl)
{
    BYTE *base = (BYTE *)mod;
    IMAGE_DATA_DIRECTORY dir = nt_headers(mod)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return FALSE;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir.VirtualAddress); d->Name; d++) {
        if (lstrcmpiA((char *)base + d->Name, dll) || !d->OriginalFirstThunk) continue;
        IMAGE_THUNK_DATA *name = (IMAGE_THUNK_DATA *)(base + d->OriginalFirstThunk);
        IMAGE_THUNK_DATA *addr = (IMAGE_THUNK_DATA *)(base + d->FirstThunk);
        for (; name->u1.AddressOfData; name++, addr++) {
            if (IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal) ||
                strcmp(((IMAGE_IMPORT_BY_NAME *)(base + name->u1.AddressOfData))->Name, fn))
                continue;
            DWORD old;
            VirtualProtect(addr, sizeof *addr, PAGE_READWRITE, &old);
            addr->u1.Function = (ULONG_PTR)repl;
            VirtualProtect(addr, sizeof *addr, old, &old);
            return TRUE;
        }
    }
    log_line("not imported: %s!%s", dll, fn);
    return FALSE;
}

/* The game's extensions (kcbutton.cox: buttons, kchisc.cox: high scores) are unpacked and loaded while it runs. */
static HMODULE WINAPI my_LoadLibraryA(LPCSTR name)
{
    if (audio_blocks_library(name)) return NULL;
    HMODULE mod = LoadLibraryA(name);
    const char *ext = name ? strrchr(name, '.') : NULL;
    log_debug("LoadLibrary %s: %p", name ? name : "(null)", mod);
    if (mod && ext && !lstrcmpiA(ext, ".cox")) {
        files_hook_extension(mod);
        window_hook_extension(mod);
    }
    return mod;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    (void)inst; (void)reserved;
    if (reason == DLL_PROCESS_DETACH) files_end();
    if (reason != DLL_PROCESS_ATTACH) return TRUE;

    char sys[MAX_PATH];
    GetSystemDirectoryA(sys, MAX_PATH);
    lstrcatA(sys, "\\winmm.dll");
    HMODULE real = LoadLibraryA(sys);
    if (!real) return FALSE;
    winmm_forward_init(real);

    GetModuleFileNameA(NULL, g_dir, MAX_PATH);
    char *slash = strrchr(g_dir, '\\');
    if (slash) slash[1] = 0;
    game_path(g_ini, "PieTubbies.ini");
    log_open();

    HMODULE exe = GetModuleHandleA(NULL), cncs = GetModuleHandleA("cncs232.dll");
    if (nt_headers(exe)->FileHeader.TimeDateStamp != EXE_TIMESTAMP || !cncs ||
        nt_headers(cncs)->FileHeader.TimeDateStamp != CNCS_TIMESTAMP) {
        log_line("not the known Pie Tubbies build: nothing is changed");
        return TRUE;
    }
    hook_iat(exe, "KERNEL32.dll", "LoadLibraryA", my_LoadLibraryA);
    hook_iat(cncs, "KERNEL32.dll", "LoadLibraryA", my_LoadLibraryA);
    files_hook_exe(exe);
    files_hook_runtime(cncs);
    audio_hook_runtime(cncs);
    window_hook_exe(exe);
    window_hook_runtime(cncs);
    log_line("Pie Tubbies Revived in %s", g_dir);
    return TRUE;
}
