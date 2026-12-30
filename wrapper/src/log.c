#include "common.h"
#include <stdarg.h>
#include <stdio.h>

int g_log_level;
static FILE *g_log;
static CRITICAL_SECTION g_lock;
static DWORD g_start;

void log_open(void)
{
    char path[MAX_PATH];
    g_log_level = env_int("PIETUB_LOG_LEVEL", GetPrivateProfileIntA("Debug", "LogLevel", 0, g_ini));
    if (g_log_level <= 0) return;
    InitializeCriticalSection(&g_lock);
    game_path(path, "PieTubbies_log.txt");
    g_log = fopen(path, "w");
    g_start = GetTickCount();
}

void log_line(const char *fmt, ...)
{
    if (!g_log) return;
    DWORD err = GetLastError();
    EnterCriticalSection(&g_lock);
    fprintf(g_log, "%7lu ", GetTickCount() - g_start);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
    LeaveCriticalSection(&g_lock);
    SetLastError(err);
}
