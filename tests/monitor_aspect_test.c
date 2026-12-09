/* src/launcher/monitor_aspect.c: "Auto" aspect from the monitor's size, as
 * the game's RECOMP_ASPECT; nothing when the shape is unknown or not wide. */
#include "../src/launcher/monitor_aspect.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    char buf[32];

    /* Wide monitors: their shape. */
    CHECK(monitor_aspect(1920, 1080, buf, sizeof buf) && !strcmp(buf, "1.7778"));
    CHECK(monitor_aspect(3440, 1440, buf, sizeof buf) && !strcmp(buf, "2.3889"));
    CHECK(monitor_aspect(5120, 1440, buf, sizeof buf) && !strcmp(buf, "3.5556"));

    /* 4:3, 5:4 and portrait: the game stays 4:3. */
    CHECK(!monitor_aspect(1024, 768, buf, sizeof buf) && !*buf);
    CHECK(!monitor_aspect(1280, 1024, buf, sizeof buf) && !*buf);
    CHECK(!monitor_aspect(1080, 1920, buf, sizeof buf) && !*buf);

    /* Unknown size. */
    CHECK(!monitor_aspect(0, 0, buf, sizeof buf) && !*buf);
    CHECK(!monitor_aspect(1920, -1, buf, sizeof buf) && !*buf);

    if (fails) return 1;
    puts("monitor_aspect_test: ok");
    return 0;
}
