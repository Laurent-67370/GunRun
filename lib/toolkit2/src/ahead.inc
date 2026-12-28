/* Dormant onion turrets have fixed centers relative to the building.
 * Fetch the closed pose from the cart only until its leading sprite
 * column enters the 304-pixel playfield. Thereafter live pose wins. */
static void ms2_dome_ahead(void){
    if(!ms2_town)return;
    MS2Plane *p=ms2_plane+2;
    int cam=p->origin*16-p->x;
    static const struct {int left,descriptor;} turrets[]={
        {1938,0x1719f8},{2039,0x171992},{2122,0x171a6a}
    };
    int pad=(ng_screen_w-320)/2;
    for(int j=0;j<3;j++){
        int x=turrets[j].left-cam;
        if(x<312 || x>=320+pad)continue;
        int q=turrets[j].descriptor;
        int count=ms2_word(q)>>8,anchor=x+pad-(int16_t)ms2_word(q+2);
        q+=2;
        if(count>5)continue;
        for(int k=0;k<count;k++){
            int u=anchor+(int16_t)ms2_word(q),v=p->y+105-(int16_t)ms2_word(q+2);
            int w=ms2_word(q+4)>>8,h=ms2_word(q+4)&255;
            if(!h || h>9 || !w || w>3)break;
            q+=6;
            for(int c=0;c<w;c++,u+=16,q+=h*2)
                if(u<ng_screen_w && ms2_side_n<80)
                    ms2_side[ms2_side_n++]=(MS2Side){u,v,h,q,0x7910,65};
        }
    }
}
/* The stationary wreck can lose its last column while still inside the
 * wide viewport. Track only its confirmed position and palette.
 * Drop the cache on a reset, a scene change or discontinuous scroll. */
static void ms2_wreck_tail(void){
    static struct { int world,y,attr; } last;
    static int64_t clock;
    static int oldcam;
    MS2Plane *p=ms2_plane+2;
    int cam=p->origin*16-p->x;
    if(!ms2_town || cam<1420 || cam>1680 || !clock ||
       ng_frame_start-clock!=NG_CLOCKS_PER_FRAME || cam<oldcam || cam-oldcam>10)
        memset(&last,0,sizeof last);
    if(!ms2_town || cam<1420 || cam>1680)return;
    clock=ng_frame_start;oldcam=cam;
    int found=0;
    for(int i=193;i<381;i++){
        if((lspc_vram[0x8200+i]&63)!=3 || lspc_vram[64*i]!=0xc37d || (lspc_vram[64*i+1]&255)!=16)continue;
        int x=ms2_x(i),v=(-(lspc_vram[0x8200+i]>>7))&511;
        if(x+cam<1600 || x+cam>1618 || v<144 || v>186)continue;
        found=1;
        last.world=cam+x;
        last.y=v-p->y;
        last.attr=lspc_vram[64*i+1];
    }
    if(!found && last.world && last.world-cam<0){
        int x=last.world-cam+(ng_screen_w-320)/2;
        int top=p->y+last.y;
        for(int i=0;i<3 && x> -16 && ms2_side_n<80;i++,x-=16){
            const int data[]={0x16d6a4,0x16d69e,0x16d690};
            ms2_side[ms2_side_n++]=(MS2Side){x,top-(i==2?16:0),i==2?4:3,data[i],last.attr,193};
        }
    }
}
