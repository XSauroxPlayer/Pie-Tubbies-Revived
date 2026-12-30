/* The game writes its scores in C:\Windows (cncscore.ini, one section per full path of the exe) and its temporary files
   in %TEMP%, and looks for its help where the author's disk had it. All of it stays in the game folder. */
#include "common.h"
#include <shellapi.h>
#include <string.h>

static char g_scores[MAX_PATH];
static char g_temp[MAX_PATH];   /* with a trailing backslash; the runtime itself empties leftovers of killed runs */

static DWORD WINAPI my_GetTempPathA(DWORD size, LPSTR out)
{
    CreateDirectoryA(g_temp, NULL);
    DWORD attr = GetFileAttributesA(g_temp), len = lstrlenA(g_temp);
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY) || size <= len)
        return GetTempPathA(size, out);   /* e.g. the game was put in a read-only folder */
    lstrcpynA(out, g_temp, size);
    return len;
}

static DWORD WINAPI my_GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR def, LPSTR out, DWORD size, LPCSTR file)
{
    (void)section; (void)file;
    return GetPrivateProfileStringA("Scores", key, def, out, size, g_scores);
}

static BOOL WINAPI my_WritePrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR value, LPCSTR file)
{
    (void)section; (void)file;
    BOOL ok = WritePrivateProfileStringA("Scores", key, value, g_scores);
    log_debug("score %s=%s: %d", key ? key : "(null)", value ? value : "(null)", ok);
    return ok;
}

/* cnc.ini in the Windows folder: options of the authoring program, never there for a player */
static UINT WINAPI my_GetPrivateProfileIntA(LPCSTR section, LPCSTR key, INT def, LPCSTR file)
{
    (void)section; (void)key; (void)file;
    return def;
}

static HINSTANCE WINAPI my_ShellExecuteA(HWND hwnd, LPCSTR verb, LPCSTR file, LPCSTR args, LPCSTR dir, INT show)
{
    char local[MAX_PATH];
    const char *name = file ? strrchr(file, '\\') : NULL;
    if (name && !lstrcmpiA(name + 1, "Tubbies.html")) {
        game_path(local, "Tubbies.html");
        file = local;
    }
    log_line("opens %s", file ? file : "(null)");
    if (env_int("PIETUB_NOHELP", 0)) return (HINSTANCE)33;   /* tests: no browser */
    return ShellExecuteA(hwnd, verb, file, args, dir, show);
}

void files_hook_exe(HMODULE exe)
{
    game_path(g_scores, "PieTubbies-scores.ini");
    game_path(g_temp, "temp\\");
    hook_iat(exe, "KERNEL32.dll", "GetTempPathA", my_GetTempPathA);
    hook_iat(exe, "SHELL32.dll", "ShellExecuteA", my_ShellExecuteA);
}

void files_hook_runtime(HMODULE cncs)
{
    hook_iat(cncs, "KERNEL32.dll", "GetPrivateProfileIntA", my_GetPrivateProfileIntA);
}

void files_hook_extension(HMODULE cox)
{
    char path[MAX_PATH];
    GetModuleFileNameA(cox, path, MAX_PATH);
    const char *name = strrchr(path, '\\');
    if (!name || lstrcmpiA(name + 1, "kchisc.cox")) return;
    hook_iat(cox, "KERNEL32.dll", "GetPrivateProfileStringA", my_GetPrivateProfileStringA);
    hook_iat(cox, "KERNEL32.dll", "WritePrivateProfileStringA", my_WritePrivateProfileStringA);
}

void files_end(void)
{
    if (g_temp[0]) RemoveDirectoryA(g_temp);   /* only when empty: a second copy of the game may be running */
}
