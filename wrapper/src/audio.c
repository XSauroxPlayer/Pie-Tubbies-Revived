/* Sound is left to the game and Windows; this only silences the tests. */
#include "common.h"
#include <mmsystem.h>
#include <string.h>

static int g_mute;
static MCIERROR (WINAPI *real_mciSendCommandA)(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR);
static MMRESULT (WINAPI *real_waveOutOpen)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
static MMRESULT (WINAPI *real_waveOutWrite)(HWAVEOUT, LPWAVEHDR, UINT);

static MCIERROR WINAPI my_mciSendCommandA(MCIDEVICEID id, UINT msg, DWORD_PTR flags, DWORD_PTR params)
{
    MCIERROR err = MCIERR_INVALID_DEVICE_NAME;
    if (g_mute != 1) err = g_mute == 2 && msg == MCI_PLAY ? 0 : real_mciSendCommandA(id, msg, flags, params);
    if (msg == MCI_OPEN && (flags & MCI_OPEN_ELEMENT))
        log_debug("mci open %s: %lu", ((MCI_OPEN_PARMSA *)params)->lpstrElementName, err);
    else log_debug("mci message %x flags %lx: %lu", msg, (unsigned long)flags, err);
    return err;
}

static MMRESULT WINAPI my_waveOutOpen(LPHWAVEOUT out, UINT dev, LPCWAVEFORMATEX fmt, DWORD_PTR cb, DWORD_PTR inst, DWORD flags)
{
    MMRESULT r = g_mute == 1 ? MMSYSERR_NODRIVER : real_waveOutOpen(out, dev, fmt, cb, inst, flags);
    log_debug("waveOutOpen %lu Hz %u bit %u ch: %u", fmt->nSamplesPerSec, fmt->wBitsPerSample, fmt->nChannels, r);
    return r;
}

static MMRESULT WINAPI my_waveOutWrite(HWAVEOUT out, LPWAVEHDR hdr, UINT size)
{
    BYTE peak = 0;
    for (DWORD i = 0; i < hdr->dwBufferLength; i++) {
        BYTE v = ((BYTE *)hdr->lpData)[i];
        BYTE a = v > 128 ? v - 128 : 128 - v;
        if (a > peak) peak = a;
    }
    if (g_mute == 2) memset(hdr->lpData, 0, hdr->dwBufferLength);
    MMRESULT r = real_waveOutWrite(out, hdr, size);
    log_debug("waveOutWrite %lu bytes, 8-bit peak %u: %u", hdr->dwBufferLength, peak, r);
    return r;
}

BOOL audio_blocks_library(const char *name)
{
    return g_mute && name && !_strnicmp(name, "dsound", 6);
}

void audio_hook_runtime(HMODULE cncs)
{
    g_mute = env_int("PIETUB_NOSOUND", 0);
    if (!g_mute && g_log_level < 2) return;
    char sys[MAX_PATH];
    GetSystemDirectoryA(sys, MAX_PATH);
    lstrcatA(sys, "\\winmm.dll");
    HMODULE real = GetModuleHandleA(sys);   /* loaded by main.c */
    real_mciSendCommandA = (void *)GetProcAddress(real, "mciSendCommandA");
    real_waveOutOpen = (void *)GetProcAddress(real, "waveOutOpen");
    real_waveOutWrite = (void *)GetProcAddress(real, "waveOutWrite");
    hook_iat(cncs, "WINMM.dll", "mciSendCommandA", my_mciSendCommandA);
    hook_iat(cncs, "WINMM.dll", "waveOutOpen", my_waveOutOpen);
    hook_iat(cncs, "WINMM.dll", "waveOutWrite", my_waveOutWrite);
}
