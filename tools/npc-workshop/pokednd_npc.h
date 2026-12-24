#ifndef POKEDND_NPC_H
#define POKEDND_NPC_H
#include <stdint.h>
/* Mode 3 or a host RGB555 framebuffer. Atlas order is Townsfolk R5. */
typedef struct { uint16_t colors[256]; uint8_t frame[16][1024]; } PdnNpcSprite;
enum PdnFacing { PDN_SOUTH, PDN_NORTH, PDN_WEST, PDN_EAST };
enum PdnPose { PDN_IDLE, PDN_A, PDN_B, PDN_ATTACK };
static inline void pdn_draw_npc(volatile uint16_t *dst,int width,int height,int stride,
 const PdnNpcSprite *npc,int left,int top,unsigned facing,unsigned pose) {
 if (!dst || !npc || facing>=4 || pose>=4 || width<=0 || height<=0 ||
     stride<width || left<=-32 || top<=-32 || left>=width || top>=height) return;
 const uint8_t *f=npc->frame[4*facing+pose];
 for(int y=0;y<32;y++)for(int x=0;x<32;x++){
  int i=left+x,j=top+y; uint8_t c=f[32*y+x];
  if(c && i>=0 && j>=0 && i<width && j<height)dst[j*stride+i]=npc->colors[c];
 }
}
#endif
