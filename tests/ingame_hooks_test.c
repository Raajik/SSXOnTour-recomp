/* src/game_hooks.c: "in game" follows the race camera, with RECOMP_INGAME_MS
 * of slack, and widescreen needs both a wide target and being in game. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void ssxot_CameraUsed(uint32_t now_ms);
int ssxot_InGameAt(uint32_t now_ms);
void ssx3_SetAspect(float a);
int ssx3_WidescreenNow(void);
uint32_t ssxot_NowMs(void);

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    setenv("RECOMP_INGAME_MS", "100", 1);

    /* Title and menus: no camera yet. */
    CHECK(!ssxot_InGameAt(0));
    CHECK(!ssxot_InGameAt(5000));

    /* Race: in game up to the window's end, out after it. */
    ssxot_CameraUsed(1000);
    CHECK(ssxot_InGameAt(1000));
    CHECK(ssxot_InGameAt(1100));
    CHECK(!ssxot_InGameAt(1101));

    /* The millisecond clock wrapping mid-race. */
    ssxot_CameraUsed(0xFFFFFFF0u);
    CHECK(ssxot_InGameAt(0x10));
    CHECK(!ssxot_InGameAt(0x100));

    /* Widescreen: wide target and in game, never 4:3. */
    ssxot_CameraUsed(ssxot_NowMs());
    ssx3_SetAspect(16.0f / 9.0f);
    CHECK(ssx3_WidescreenNow());
    ssx3_SetAspect(4.0f / 3.0f);
    CHECK(!ssx3_WidescreenNow());

    if (fails) return 1;
    puts("ingame_hooks_test: ok");
    return 0;
}
