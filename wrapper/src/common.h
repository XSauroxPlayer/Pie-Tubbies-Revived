/* Pie Tubbies Revived: our winmm.dll, loaded from the game folder by the unchanged Pie Tubbies.exe (1999, Click & Create). */
#pragma once
#include <windows.h>

/* log.c: PieTubbies_log.txt next to the game. PIETUB_LOG_LEVEL (or [Debug] LogLevel): 0 off, 1 important, 2 debug. */
extern int g_log_level;
void log_open(void);
void log_line(const char *fmt, ...);
#define log_debug(...) do { if (g_log_level >= 2) log_line(__VA_ARGS__); } while (0)

/* main.c */
extern char g_dir[MAX_PATH];   /* the game folder, with a trailing backslash */
extern char g_ini[MAX_PATH];   /* our settings: PieTubbies.ini in the game folder */
void game_path(char *out, const char *name);   /* name relative to the game folder -> full path (MAX_PATH) */
BOOL hook_iat(HMODULE mod, const char *dll, const char *fn, void *repl);
int env_int(const char *name, int def);

/* winmm_fwd.c (generated) */
void winmm_forward_init(HMODULE sys);

/* files.c: scores, temporary files and help stay in the game folder */
void files_hook_exe(HMODULE exe);
void files_hook_runtime(HMODULE cncs);
void files_hook_extension(HMODULE cox);
void files_end(void);

/* audio.c: PIETUB_NOSOUND (tests): 1 no sound devices, 2 real devices but nothing is heard */
void audio_hook_runtime(HMODULE cncs);
BOOL audio_blocks_library(const char *name);

/* window.c: resizable, enlarged window */
void window_hook_exe(HMODULE exe);
void window_hook_runtime(HMODULE cncs);
void window_hook_extension(HMODULE cox);
