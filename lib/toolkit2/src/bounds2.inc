static int ms2_playpad;
/* NGH-241 only. Modifications apply to the runtime's private program copy. */
static void ms2_put(uint8_t *p,int a,int v){unsigned u=(uint16_t)v;p[a]=u>>8;p[a+1]=u;}
static void ms2_bounds(uint8_t *p,int width){
    const char *opt=getenv("MSLUG_EXTENDED");
    if(!ms2_p || ng_raw_wide || !opt || strcmp(opt,"1") || (width!=400 && width!=360))return;
    const int pad=(width-320)/2;
    // Keep scripted search limits separate from the shared bounding-box checks.
    static const struct {int a,v,delta;} sites[]={
       {0x30d6,0,-1},{0x30e6,320,1},{0x30fa,320,1},{0x310a,0,-1},
       {0x318e,0,-1},{0x3196,320,1},{0x31a2,320,1},{0x31aa,0,-1},
       {0x898da,16,1},{0x898de,352,2},{0x89a88,16,1},{0x89a8c,352,2},
       {0xc0270,16,1},{0xc0274,352,2}
    };
    for(unsigned j=0;j<sizeof sites/sizeof *sites;j++)
        if(ms2_word(sites[j].a)!=(unsigned)sites[j].v)return;
    for(int a=0x8ed2c;a<=0x8ed34;a+=8)
        if(ms2_word(a)!=28||ms2_word(a+4)!=264)return;
    for(unsigned j=0;j<sizeof sites/sizeof *sites;j++)
        ms2_put(p,sites[j].a,sites[j].v+sites[j].delta*pad);
    ms2_playpad=pad;
    // Both players use these two horizontal limits, including vehicle transitions.
    for(int a=0x8ed2c;a<=0x8ed34;a+=8){
        ms2_put(p,a,15-pad);
        ms2_put(p,a+4,290+2*pad);
    }
    // Only simple progress waits directly followed by a world actor.
    // Preserve time gates, camera locks, bosses and already-visible entries.
    int count=0;
    for(int a=0xe061c;a<=0xee7aa;a+=2){
        if(ms2_word(a)!=6 || ms2_word(a+4)!=65535 || p[a+6]!=7)continue;
        int size=p[a+7],flags=p[a+9],at=ms2_word(a+2),routine=ms2_word(a+10);
        if(size<10||size>64||(size&1)||routine%4||routine>=0x600||at<=0||at>=0x6000)continue;
        int x=(int16_t)ms2_word(a+12),relative=flags&8;
        int sx=relative?x:x-at;
        if(sx<320 || sx>384)continue;
        int delta=pad+(sx<336?16:0);
        if(at<delta)delta=at;
        ms2_put(p,a+2,at-delta);
        if(relative)ms2_put(p,a+12,x+delta);
        count++;
    }
    fprintf(stderr,"[ms2] expanded playfield margin=%d events=%d\n",pad,count);
}
