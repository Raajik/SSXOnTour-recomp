/* HUD at the screen edges: the layout rules (vkr_hud.c), without the
 * renderer's state, so they can be tested (tests/hud_layout_test.c).
 * Boxes are in guest pixels (640x480). */
#ifndef VKR_HUD_H
#define VKR_HUD_H

#define HUD_TOUCH_PX  4.0f             /* gap still counted as touching */
#define HUD_MOTION_PX 24.0f            /* sideways drift allowed against last frame:
                                          the music notification slides in ~8 px a frame */
#define HUD_PIECE_MAX 0.45f            /* of the guest width; the notification body is 0.36 */
#define HUD_MAX_BOXES 512

typedef struct { float x0, x1, y0, y1; } HudBox;
/* shift: the placement in use; pending/pend_n: a different placement and
 * for how many frames in a row the element's box has asked for it;
 * changed: the frame the placement last changed, from: what it was before
 * (the flicker report). */
typedef struct { HudBox b; float shift, pending, from; int pend_n; unsigned changed; } HudGroup;

int   hud_near(const HudBox *a, const HudBox *b, float dx);
/* 1: the two pieces belong to the same element. */
int   hud_touch(const HudBox *a, const HudBox *b);
/* The NDC x offset for an element's box on a guest screen gw wide; sq is the
 * shaders' squeeze2d, margin the inset (0..1) of the way to the edge. */
float hud_place(const HudBox *b, float gw, float sq, float margin);
/* hud_place for an element whose placement is cur: an element at an edge
 * holds it until its centre is well past the third's line. */
float hud_place_kept(const HudBox *b, float cur, float gw, float sq, float margin);
/* Joins n pieces (n <= HUD_MAX_BOXES) on a guest screen gw wide into
 * elements; writes each element's box to group[] and returns how many. */
int   hud_group(const HudBox *box, int n, float gw, HudBox *group);
/* The element of last frame's (group[0..n-1]) a draw's box falls in, -1 if none. */
int   hud_find(const HudBox *b, const HudGroup *group, int n);

#endif
