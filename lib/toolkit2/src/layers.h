#ifndef NG_EXT_LAYERS_H
#define NG_EXT_LAYERS_H
#include "extended.h"
#include <string.h>

/* A game supplies a map identity, a measured scroll position and strips
 * decoded from its own layer format. A recycled hardware slot never names
 * a cached column. A zero tile is valid history (e.g. destroyed scenery). */
typedef struct {uint16_t tile,attr;} ExtCell;
typedef struct {
    int world,top;
    uint32_t seen[8];
    ExtCell cell[256];
} ExtStrip;
typedef struct {
    unsigned map,ring;
    int base,x,y;
    int64_t frame;
    ExtStrip strips[64];
} ExtLayer;
static inline int ext_begin(ExtLayer *p,unsigned map,unsigned ring,int base,
                            int x,int y,int limit,int64_t now,int64_t period){
    int reset=p->map!=map || p->ring!=ring || p->base!=base ||
        !ext_contiguous(now,p->frame,period) || !ext_can_reuse(x-p->x,y-p->y,limit);
    if(reset)for(int k=0;k<64;k++)memset(p->strips[k].seen,0,sizeof p->strips[k].seen);
    p->map=map;p->ring=ring;p->base=base;p->x=x;p->y=y;p->frame=now;
    return reset;
}
static inline ExtStrip *ext_strip(ExtLayer *p,int world,int top,int replace){
    ExtStrip *s=&p->strips[world&63];
    if(replace || s->world!=world || s->top!=top)memset(s->seen,0,sizeof s->seen);
    s->world=world;s->top=top;return s;
}
static inline void ext_store(ExtStrip *s,int row,unsigned tile,unsigned attr){
    unsigned i=(unsigned)(row-s->top);
    if(i>=256)return;
    s->cell[i].tile=(uint16_t)tile;s->cell[i].attr=(uint16_t)attr;
    s->seen[i>>5]|=1u<<(i&31);
}
static inline const ExtCell *ext_read(const ExtLayer *p,int world,int row){
    const ExtStrip *s=&p->strips[world&63];
    unsigned i=(unsigned)(row-s->top);
    if(s->world!=world || i>=256 || !(s->seen[i>>5]&(1u<<(i&31))))return NULL;
    return &s->cell[i];
}
/* Only infer a runtime animation override when the same tile on this
 * map row has been submitted with it. Unrelated layers can share a
 * scanline (e.g. falling water behind a stationary wreck). */
static inline unsigned ext_streamed_animation(const ExtLayer *layer,int first,int count,
                                   int row,unsigned tile,unsigned attr){
    if((attr&12) || (tile&3) || count>32)return 0;
    unsigned flags=0;
    for(int i=0;i<count;i++){
        const ExtCell *cell=ext_read(layer,first+i,row);
        if(!cell || cell->tile!=tile || (cell->attr&~12u)!=attr)continue;
        unsigned live=cell->attr&12;
        if(!live || (flags && flags!=live))return 0;
        flags=live;
    }
    return flags;
}

/* Repeated art can score perfectly in the wrong part of the same map.
 * Only compare positions from the same world coordinate system. The
 * tolerance is for one pending tile upload, never a whole ring. */
static inline int ext_pose_allowed(unsigned map,int fitted_x,unsigned active_map,
                                   int submitted_x,int tolerance){
    if(map!=active_map)return 1;
    int64_t delta=(int64_t)fitted_x-submitted_x;
    return delta>=-tolerance && delta<=tolerance;
}
/* Only one source may composite a given scrolling layer. A matched live
 * map takes precedence over a second fit inferred from a subset of rows. */
static inline int ext_owned(const ExtLayer *live,unsigned map,int64_t frame){
    return live->frame==frame && live->map==map && map!=0;
}

/* A recycled SCB slot is valid only at its submitted map position.
 * Compare modulo the hardware ring without treating the map as a loop. */
static inline int ext_aligned(int slot,int sx,int origin){
    return ext_delta512(sx,origin+16*slot)==0;
}
static inline void ext_draw(ExtView view,uint32_t *row,int x,const uint8_t *gfx,
                            unsigned mask,unsigned tile,unsigned attr,int u,int v,
                            int anim,unsigned counter,const uint32_t *pens){
    if(!ext_margin(view,x))return;
    unsigned pen=ext_tile_pen(gfx,mask,tile,attr,u,v,anim,counter);
    if(pen)row[x]=pens[pen];
}
#endif
