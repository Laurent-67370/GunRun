/* NGH-241 object records hold one or more rectangles, each an (x,y)
 * origin, byte width and height, then column-major tile IDs. Recover
 * only side columns of objects with live, matching in-view columns.
 * These draw commands consume no slots and never write back to VRAM. */
typedef struct { int x,y,h,tiles; } MS2Piece;
typedef struct { int count; MS2Piece piece[16]; } MS2Shape;
typedef struct { int x,y,h,tiles,attr,slot; } MS2Side;
static MS2Shape ms2_shapes[640];
static int ms2_shapes_n;
static MS2Side ms2_side[80];
static int ms2_side_n;

static void ms2_catalog(int start,int end) {
    for(int ptr=start;ptr<end && ms2_shapes_n<640;ptr+=2){
        unsigned head=ms2_word(ptr);
        if((head&255)!=16 || !(head>>8) || (head>>8)>8)continue;
        int q=ptr+2,ok=1;
        MS2Shape *s=&ms2_shapes[ms2_shapes_n];
        s->count=0;
        for(unsigned r=0;r<head>>8;r++){
            int x=(int16_t)ms2_word(q),y=-(int16_t)ms2_word(q+2);
            int size=ms2_word(q+4),w=size>>8,h=size&255;
            q+=6;
            if(w<1 || h<1 || h>12 || s->count+w>16 || x< -160 || x>160 || y< -192 || y>192){
                ok=0;break;
            }
            for(int k=0;k<w;k++,q+=2*h)
                s->piece[s->count++]=(MS2Piece){x+16*k,y,h,q};
        }
        if(ok && s->count>1)ms2_shapes_n++;
    }
}
static int ms2_piece_match(const MS2Piece *c,int n){
    if((lspc_vram[0x8200+n]&127)!=c->h || (lspc_vram[0x8000+n]&4095)!=4095)return 0;
    for(int j=0;j<c->h;j++)
        if(lspc_vram[64*n+2*j]!=ms2_word(c->tiles+2*j))return 0;
    return 1;
}
static void ms2_side_fit(int n,int lo,int hi){
    int attr=lspc_vram[64*n+1];
    if((attr&254)!=16)return;
    int sx=ms2_x(n),sy=(-(lspc_vram[0x8200+n]>>7))&511;
    if((sx>12 && sx<284) || sx< -16 || sx>320 || sy>=240)return;
    int best=0,flip=attr&1,ax=0,ay=0;
    const MS2Shape *match=NULL;
    unsigned missing=0;
    for(int i=0;i<ms2_shapes_n;i++){
        const MS2Shape *s=&ms2_shapes[i];
        for(int j=0;j<s->count;j++){
            const MS2Piece *ref=&s->piece[j];
            if(ref->h<2 || !ms2_piece_match(ref,n))continue;
            int ox=sx-(flip?-ref->x:ref->x),oy=sy-ref->y;
            int score=0,ok=1;
            unsigned out=0;
            for(int k=0;k<s->count;k++){
                const MS2Piece *c=&s->piece[k];
                int x=ox+(flip?-c->x:c->x),y=oy+c->y;
                if(x<= -8 || x>=312){out|=1u<<k;continue;}
                int found=0;
                for(int m=lo;m<hi;m++){
                    if(ms2_x(m)!=x || ((-(lspc_vram[0x8200+m]>>7))&511)!=(y&511) ||
                       lspc_vram[64*m+1]!=attr || !ms2_piece_match(c,m))continue;
                    score+=c->h;found=1;break;
                }
                if(!found){ok=0;break;}
            }
            if(ok && out && score>best){
                best=score;match=s;missing=out;ax=ox;ay=oy;
            }
        }
    }
    if(!match)return;
    int pad=(ng_screen_w-320)/2;
    for(int k=0;k<match->count && ms2_side_n<80;k++){
        if(!(missing&(1u<<k)))continue;
        const MS2Piece *c=&match->piece[k];
        int x=ax+(flip?-c->x:c->x)+pad,y=ay+c->y;
        if(x+16<=0 || x>=ng_screen_w)continue;
        int present=0;
        for(int j=0;j<ms2_side_n;j++)
            if(ms2_side[j].x==x && ms2_side[j].y==y && ms2_side[j].tiles==c->tiles)present=1;
        if(!present)ms2_side[ms2_side_n++]=(MS2Side){x,y,c->h,c->tiles,attr,n};
    }
}
#include "ahead.inc"
static void ms2_side_prepare(void){
    ms2_side_n=0;
    if(!ms2_p || ng_raw_wide || !ms2_plane[2].valid || ms2_plane[2].origin<50)return;
    if(!ms2_shapes_n){
        ms2_catalog(0x149100,0x149400);
        ms2_catalog(0x157e00,0x159000);
        ms2_catalog(0x16a000,0x16b500);
        ms2_catalog(0x16cfb4,0x16d87e);
        ms2_catalog(0x171992,0x171adc);
    }
    ms2_dome_ahead();
    ms2_wreck_tail();
    for(int n=65;n<381;n++){
        if((n>=161 && n<193) || !(lspc_vram[0x8200+n]&63))continue;
        if(n<161 && lspc_vram[n*64+1]!=0x7910)continue;
        ms2_side_fit(n,n<161?65:193,n<161?161:381);
    }
}
static void ms2_side_draw(int slot,int scanline,uint32_t *row){
    int pad=(ng_screen_w-320)/2;
    for(int i=0;i<ms2_side_n;i++){
        const MS2Side *c=&ms2_side[i];
        int y=scanline-c->y;
        if(c->slot!=slot || y<0 || y>=16*c->h)continue;
        int tile=ms2_word(c->tiles+2*(y>>4));
        if(!tile)continue;
        tile|=(c->attr&240)<<12;
        const uint8_t *gfx=s_spr+((tile&s_spr_tiles_mask)<<8)+(y&15)*16;
        for(int u=0;u<16;u++){
            int x=c->x+u;
            if(x<0 || x>=ng_screen_w || (x>=pad+8 && x<pad+312))continue;
            int ink=gfx[(c->attr&1)?15-u:u];
            if(ink)row[x]=s_pens[s_pal_bank][16*(c->attr>>8)+ink];
        }
    }
}
