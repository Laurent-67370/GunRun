/* Extended, NGH-241 only. When an attract sequence clears the SCB
 * tables during active scanout, a flat backdrop can replace the lower
 * scenery before the next screen starts. Keep the last completed demo
 * picture across that teardown. Never retain a credit/start or a load. */
static void ms2_demo_end(uint32_t *last){
    static uint32_t picture[400*224];
    static int phase,width,hold;
    static int64_t clock;
    if(!ms2_p || !ms2_playpad || ng_raw_wide ||
       (ng_screen_w!=360 && ng_screen_w!=400))return;
    const uint8_t *r=bus_wram();
    int demo=ms2_dir16(r+0xc31e),part=ms2_dir16(r+0xc320);
    if(demo!=7 || (part!=1 && part!=2)){hold=0;return;}
    if(ng_frame_start-clock!=NG_CLOCKS_PER_FRAME || part!=phase || width!=ng_screen_w)hold=0;
    phase=part;width=ng_screen_w;clock=ng_frame_start;
    uint32_t *base=last-(NG_SCREEN_H-1)*width;
    size_t bytes=width*NG_SCREEN_H*sizeof(*base);
    int loaded=ms2_dir32(r+0xc564)||ms2_dir32(r+0xd5ea);
    if(loaded){
        memcpy(picture,base,bytes);
        hold=3;
    }else if(hold){
        uint32_t fill=base[190*width+width/2];
        int flat=0;
        for(int x=width/2-144;x<width/2+144;x++)flat+=base[190*width+x]==fill;
        // A descriptor may clear one frame before the backdrop fills.
        // Keep the bounded window alive across that intact frame.
        if(!(fill&0xffffff)){hold=0;return;}
        if(flat<160){hold--;return;}
        memcpy(base,picture,bytes);
        hold--;
    }
}
