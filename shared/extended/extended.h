#ifndef NEO_EXTENDED_RENDERER_H
#define NEO_EXTENDED_RENDERER_H
/* Shared, allocation-free C/C++ renderer. All positions are framebuffer pixels
   except world columns. Game adapters own the maps, palette and layer slots. */
#include <stdint.h>
typedef struct { int width,pad,left,right; } ExtView;
static inline ExtView ext_view(int width,int aperture){
    int pad=width>320?(width-320)/2:0;
    int margin=pad && aperture>=0 && aperture<=320?(width-aperture)/2:0;
    ExtView v={width,pad,margin,width-margin};
    return v;
}
static inline int ext_margin(ExtView v,int x){
    return (unsigned)x<(unsigned)v.width && (x<v.left || x>=v.right);
}
static inline int ext_delta512(int current,int previous){
    return (int)(((unsigned)current-(unsigned)previous+256u)&511u)-256;
}
static inline int ext_can_reuse(int dx,int dy,int maxStep){
    return dx>=-maxStep && dx<=maxStep && dy>=-maxStep && dy<=maxStep;
}
static inline int ext_column(int world,int base,int count,int loop){
    if(count<=0)return -1;
    int64_t n=(int64_t)world-base;
    if(loop){n%=count;if(n<0)n+=count;}
    return n>=0 && n<count?(int)n:-1;
}
static inline int ext_contiguous(int64_t now,int64_t previous,int64_t period){
    return previous!=0 && (now==previous || now-previous==period);
}
/* Nearest instance of the 32-column hardware ring, including negative scroll. */
static inline int ext_world_column(int slot,int screen,int predicted){
    int x=screen-predicted;
    return (x-ext_delta512(x,16*slot))/16;
}
/* Only accept a position supported by the same live columns on both axes. */
static inline int ext_consensus(const int *x,const int *y,int n,int *ox,int *oy){
    int best=0;
    for(int i=0;i<n;i++){
        int hits=0;
        for(int j=0;j<n;j++) hits+=x[i]==x[j] && y[i]==y[j];
        if(hits>best){best=hits;*ox=x[i];*oy=y[i];}
    }
    return best;
}
static inline unsigned ext_tile_pen(const uint8_t *gfx,unsigned mask,unsigned tile,
                                    unsigned attr,int u,int y,int animate,unsigned counter){
    tile|=(attr&240u)<<12;
    if(animate){
        if(attr&8)tile=(tile&~7u)|(counter&7u);
        else if(attr&4)tile=(tile&~3u)|(counter&3u);
    }
    unsigned x=(u&15)^((attr&1)?15:0),v=(y&15)^((attr&2)?15:0);
    unsigned ink=gfx[((tile&mask)<<8)+16*v+x];
    return ink?16*(attr>>8)+ink:0;
}
typedef struct { unsigned attr,first,last; int slot; } ExtPriority;
static inline int ext_priority(ExtPriority p,int active,unsigned attr,unsigned tile){
    return active && attr==p.attr && tile>=p.first && tile<=p.last?p.slot:0;
}
/* Compositing only. Transparent sprite pixels never erase another layer. */
static inline void ext_put(ExtView v,uint32_t *row,int x,int ink,const uint32_t *pens){
    if(ink && ext_margin(v,x))row[x]=pens[ink];
}
#endif
