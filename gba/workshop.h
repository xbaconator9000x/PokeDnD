/* Optional Mode 3 scene exported by tools/npc-workshop. */
struct Actor { int x, y; const char *name; };
#include "npc_scene.h"

static int cursorX, cursorY;
static void workshop(uint16_t keys)
{
    if ((keys & KEY_LEFT) && cursorX > 0) cursorX--;
    if ((keys & KEY_RIGHT) && cursorX < SCENE_W/16-1) cursorX++;
    if ((keys & KEY_UP) && cursorY > 0) cursorY--;
    if ((keys & KEY_DOWN) && cursorY < SCENE_H/16-1) cursorY++;
    const int cx = cursorX*16+8, cy = cursorY*16+8;
    int ox = cx-120, oy = cy-72;
    if (ox > SCENE_W-240) ox = SCENE_W-240;
    if (oy > SCENE_H-144) oy = SCENE_H-144;
    if (ox < 0) ox = 0;
    if (oy < 0) oy = 0;
    for (int y=0; y<144; ++y)
        for (int x=0; x<240; ++x)
            screen[240*y+x] = x+ox<SCENE_W && y+oy<SCENE_H ?
                pixels[(y+oy)*SCENE_W+x+ox] : 0;
    fill(cx-ox-7,cy-oy+6,14,2,RGB(31,26,4));
    fill(0,144,240,16,RGB(3,4,6));
    const char *title = "D PAD INSPECT    START BATTLE";
    for (const struct Actor *a=actors; a->name; ++a)
        if (a->x==cx && a->y==cy) title=a->name;
    label(6,149,title,RGB(31,31,31));
}
