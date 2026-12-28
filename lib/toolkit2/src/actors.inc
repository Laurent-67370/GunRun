/* Capture only columns rejected by NGH-241's unrolled sprite writers.
 * Keep a separate list for each work RAM display list. No game writes. */
extern uint16_t bus_peek16(uint32_t);
typedef struct {
    int x,y,height,slot;
    uint16_t attr,zoom,tile[32];
} SideColumn;
typedef struct {int count; SideColumn c[192];} SideList;
static SideList fringe[2],presented;
static int writing=-1,showing=-1,transition;
static int64_t fringe_clock;
typedef struct {unsigned short x,y,tile;} ActorMarker;
static ActorMarker marks[2][12];
static int marked[2],pending_display;
/* NGH-241 allocates ascending from the low end and descending from the high
 * end on alternate uploads. Static neighbouring tiles can be identical in
 * consecutive lists, so evidence for a handoff must include slot direction. */
static int latched(int b){
    for(int i=0;i<marked[b];i++){
        ActorMarker *a=&marks[b][i];
        for(int n=b?223:65;n<(b?381:223);n++){
            uint16_t ctl=lspc_vram[0x8200+n];
            if((ctl&63) && (ctl>>7)==a->y && (lspc_vram[0x8400+n]>>7)==a->x &&
                lspc_vram[n*64]==a->tile)return 1;
        }
    }
    return 0;
}
static void actor_frame(void){
    showing=-1;
    if(!ms2_p || ng_raw_wide || ng_screen_w<=320)return;
    if(!fringe_clock || ng_frame_start-fringe_clock!=NG_CLOCKS_PER_FRAME){
        fringe[0].count=fringe[1].count=0;writing=-1;presented.count=0;
    }
    fringe_clock=ng_frame_start;
    unsigned sel=bus_peek16(0x106656);
    int next=(sel>>15)&1;
    pending_display=-1;
    if(writing!=next){
        /* Both selector bytes can advance a frame before the SCB upload.
         * Preserve the outgoing list before recycling its storage. */
        if(writing>=0 && latched(next) && !latched(writing)){
            pending_display=writing;
            memcpy(&presented,&fringe[next],sizeof(int)+fringe[next].count*sizeof(SideColumn));
        }
        marked[next]=fringe[next].count=0;writing=next;
    }
    showing=(sel&128)?0:1;
    if(showing==writing && latched(1-writing))showing=1-writing;
    transition=showing==writing;
    if(!transition && pending_display<0)memcpy(&presented,&fringe[showing],sizeof(int)+fringe[showing].count*sizeof(SideColumn));
}
void submit_ms2(unsigned pc,unsigned d1,unsigned d3,unsigned d6,unsigned a0,unsigned a1,unsigned a2){
    if(!ms2_p || ng_raw_wide || ng_screen_w<=320)return;
    int b=a2==0x107828?0:a2==0x108dfe?1:-1;
    if(b<0 || a1<a2-0x11d0 || a1>=a2 || (a0&1))return;
    if(writing!=b){marked[b]=fringe[b].count=0;writing=b;}
    int x=(int16_t)d3-8, pad=(ng_screen_w-320)/2;
    if(x>=-8 && x<312 && (x<40 || x>=280) && marked[b]<12)
        marks[b][marked[b]++]=(ActorMarker){x&511,(d3>>16)&511,bus_peek16(a0)};
    int h=d6>>16;
    if((x>=-8 && x<312) || x< -pad-15 || x>=320+pad || !h || h>32)return;
    int y=(512-(d3>>16))&511;
    if(y>=240 && y+h*16<528)return;
    SideList *q=&fringe[b];
    int index=(a1-(a2-0x11d0))/12;
    if(q->count>=192)return;
    SideColumn *c=&q->c[q->count++];
    c->x=x;c->y=y;c->height=h;c->slot=index;
    c->attr=d1>>16;c->zoom=(uint16_t)d1;
    for(int k=0;k<h;k++)c->tile[k]=bus_peek16(a0+2*k);
}
static void draw_fringe(int line,uint32_t *row,int behind_roof){
    if(showing<0 || !ms2_p || ng_raw_wide || ng_screen_w<=320)return;
    if(pending_display>=0){
        if(!(line&7) && latched(pending_display)){
            showing=pending_display;pending_display=-1;transition=0;
            memcpy(&presented,&fringe[showing],sizeof(int)+fringe[showing].count*sizeof(SideColumn));
        }
    }
    // The list pointer can change after line zero, even inside a frame.
    if(pending_display<0 && transition && ((bus_peek16(0x106656)&128)?0:1)!=showing){
        showing=1-showing;
        transition=0;
        memcpy(&presented,&fringe[showing],sizeof(int)+fringe[showing].count*sizeof(SideColumn));
    }
    SideList *q=&presented;
    int pad=(ng_screen_w-320)/2;
    for(int k=0;k<q->count;k++){
        SideColumn *c=&q->c[k];
        // Turret columns extend below the dome. Composite their hidden
        // shafts before the live parapet, as in the original sprite list.
        const ExtPriority roof={0xbf10,0xf38f,0xf3ef,161};
        int active=ms2_town;
        int dome=ext_priority(roof,active,c->attr,c->tile[0])!=0;
        if(dome!=behind_roof)continue;
        int dy=(line-c->y)&511;
        if(dy>=c->height*16)continue;
        int hi=dy&256;
        int z=s_zoom_rom[((c->zoom&255)<<8)|((dy&255)^(hi?255:0))];
        if(hi)z^=511;
        if((z>>4)>=c->height)continue;
        int a=c->attr;
        unsigned tile=c->tile[z>>4]|((a&240)<<12);
        if(lspc_animation_enabled()){
            if(a&8)tile=(tile&~7u)|(lspc_anim_counter&7);
            else if(a&4)tile=(tile&~3u)|(lspc_anim_counter&3);
        }
        const uint8_t *g=s_spr+((tile&s_spr_tiles_mask)<<8)+16*((z&15)^((a&2)?15:0));
        int x=c->x+pad;
        for(int j=0;j<16;j++){
            if(!s_zoom_x[(c->zoom>>8)&15][j])continue;
            int ink=g[(a&1)?15-j:j];
            ext_put(ext_view(ng_screen_w,304),row,x,ink,s_pens[s_pal_bank]+16*(a>>8));
            x++;
        }
        /* Carry the last animated stripe to a slanting cloth hem. Sample
           the active frame before the next sprite is composited. */
        if(a==0xbf10 && c->height==3 && c->x>=300 && c->x<=324 &&
           (c->tile[0]==0x2b7e || c->tile[0]==0x2bce ||
            c->tile[0]==0x2bdc || c->tile[0]==0x2bea)){
            int width=13-dy*dy/140;
            for(int j=0;j<width && x+j<ng_screen_w;j++){
                int ink=g[15-j%7];
                if(!ink)continue;
                if(j==width-1)ink=8;
                else if(j>=6-dy/6)ink=g[2+(j+dy/6)%5];
                if(ink)row[x+j]=s_pens[s_pal_bank][16*(a>>8)+ink];
            }
        }
    }
}

int save_fringe(FILE *f){
    if(!ms2_p || ng_raw_wide || ng_screen_w<=320)return 1;
    return fwrite("MS2EDGE1",1,8,f)==8 && fwrite(fringe,sizeof fringe,1,f)==1 &&
        fwrite(&presented,sizeof presented,1,f)==1 && fwrite(&writing,sizeof writing,1,f)==1 &&
        fwrite(&fringe_clock,sizeof fringe_clock,1,f)==1;
}
void load_fringe(FILE *f){
    char tag[8];marked[0]=marked[1]=0;
    showing=-1;
    if(ms2_p && !ng_raw_wide && ng_screen_w>320 && fread(tag,1,8,f)==8 &&
       !memcmp(tag,"MS2EDGE1",8) && fread(fringe,sizeof fringe,1,f)==1 &&
       fread(&presented,sizeof presented,1,f)==1 && fread(&writing,sizeof writing,1,f)==1 &&
       fread(&fringe_clock,sizeof fringe_clock,1,f)==1 && (unsigned)writing<=1){
        for(int j=0;j<3;j++){
            SideList *s=j==2?&presented:&fringe[j];
            if((unsigned)s->count>192)goto reset;
            for(int k=0;k<s->count;k++){
                SideColumn *c=&s->c[k];
                if(c->x< -55 || c->x>359 || (unsigned)c->y>511 || (unsigned)c->height>32)goto reset;
            }
        }
        return;
    }
reset:
    memset(fringe,0,sizeof fringe);presented.count=0;writing=-1;fringe_clock=0;
}
