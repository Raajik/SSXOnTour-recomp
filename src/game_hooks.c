/**
 * Game-state hooks the shared code (renderer, logs, thread dumps) asks for.
 *
 * SSX3-recomp answers these from SSX 3's own memory (game_state.c, the
 * overrides). SSX On Tour's addresses are not known yet: "in game" is
 * inferred from the race camera (below), and every other hook gives the
 * neutral answer: no menu up, no rider positions, nothing to dump. The ssx3_ names stay as the shared code uses them.
 */
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

/* The target's shape (width / height; 4/3 = no widescreen). Starts as
 * RECOMP_ASPECT; the Vulkan backend changes it at a flip when the window is
 * resized (ssx3_SetAspect). */
static volatile float s_aspect = -1.0f;

float ssx3_Aspect(void)
{
    if (s_aspect < 0.0f) {
        const char *e = getenv("RECOMP_ASPECT");
        double a = e ? atof(e) : 0;
        s_aspect = a > 4.0 / 3.0 + 0.01 ? (float)a : 4.0f / 3.0f;
    }
    return s_aspect;
}

void ssx3_SetAspect(float a)
{
    s_aspect = a > 4.0f / 3.0f + 0.01f ? a : 4.0f / 3.0f;
}

/* In game = the 3D camera (D3DXMatrixPerspectiveFovLH, ssxot_overrides.c
 * sub_002D5733) was built in the last RECOMP_INGAME_MS (default 250) ms: it
 * runs every frame of a race and never in the title or menus.
 * shortcut: a timing guess, not the game's own state; replace it with the
 * game's race-state variable once that address is found. */
static volatile uint32_t s_cam_ms;
static volatile int s_cam_seen;

void ssxot_CameraUsed(uint32_t now_ms)
{
    s_cam_ms = now_ms;
    s_cam_seen = 1;
}

int ssxot_InGameAt(uint32_t now_ms)
{
    static long window = -1;
    if (window < 0) {
        const char *e = getenv("RECOMP_INGAME_MS");
        window = e && atol(e) > 0 ? atol(e) : 250;
    }
    return s_cam_seen && now_ms - s_cam_ms <= (uint32_t)window;
}

uint32_t ssxot_NowMs(void)
{
#ifdef _WIN32
    return GetTickCount();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000);
#endif
}

int ssx3_InGame(void) { return ssxot_InGameAt(ssxot_NowMs()); }
int ssx3_InGameNow(void) { return ssx3_InGame(); }
int ssx3_InGameMenuUp(void) { return 0; }
int ssx3_WidescreenNow(void) { return ssx3_Aspect() > 4.0f / 3.0f + 0.01f && ssx3_InGame(); }
int ssx3_PlayerPos(float out[3]) { (void)out; return 0; }
int ssx3_RiderPos(int i, float out[3]) { (void)i; (void)out; return 0; }
const char *ssx3_ScreenNow(void) { return "unknown"; }
void ssx3_WhereNow(char *out, size_t n) { if (n) out[0] = 0; }
void ssx3_JobTraceDump(void) {}
void ssx3_StreamDump(void) {}
void ssx3_StrmTraceDump(void) {}
void *ssx3_lookup_trace(uint32_t va) { (void)va; return NULL; }
int ssx3_lensfx_nowait;
/* Counters SSX 3 kept for the session summary and the race-briefing trace. */
volatile int g_ssx3_events_started, g_ssx3_events_finished;
volatile int g_ssx3_at_briefing;
