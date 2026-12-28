#include "layers.h"
/* Live ROM maps for NGH-241. Derive X from the actual sprite latch, not the
 * new scroll register, which can lead the display by one game update. */
#include "ms2_directory.h"
extern uint8_t *bus_wram(void);
typedef struct {
    MS2MapInfo m;
    int live_ring,x,y; /* 0 map, 1 roof loop, 2 train panorama, 3 engine transition */
    ExtLayer layer;
} EdgeMap;
#include "temple.inc"
static EdgeMap planes[4];
static int slot_for[381];
static int map_column(const MS2MapInfo *m,int world){
    int col=world-m->base_column;
    if(m->width==32) return col&31;
    /* Factory pursuit. VRAM columns advance beyond the directory and
     * cycle through the last 32 columns, including the animated water. */
    if(m->map==0x275e74 && m->width==160 && col>=160)return 128+(col&31);
    return ext_column(world,m->base_column,m->width,0);
}
/* The city streamer changes descriptors up to one ring before the
 * outgoing facade leaves the display. Locate each column in its own map
 * while using a single latched origin and shared cache for both. */
static unsigned city_cell(const MS2MapInfo *m,int world,int row){
    if(m->descriptor==0xcac82 && world>=0 && world<200 && row>=-8 && row<20)
        return 0x2512d8+4*(world*28+row+8);
    int col=map_column(m,world);
    return col<0||row<0||row>=(int)m->height?0:m->map+4*(col*m->height+row);
}
/* Train tracks and skyline rotate through the SCB ring even when the
 * ROM descriptor is temporarily empty. Recover phase from live columns. */
/* Only the train's second plane changes its slot height mid-scroll.
 * Match live slot content to the game's six map ranges before extending a
 * disabled column. Reusing a tree's origin for a bridge puts water in the sky. */
static int track_start[32],track_rows[32];
static int track_offset(int h){return h==5?15:(h==4||h==8)?16:0;}
static int track_shape(int n,int fallback){
    unsigned t=lspc_vram[0x8200+n]&63;
    if(t==20 || t==8 || t==5 || t==4)return t;
    int score=1,best=fallback;
    for(int col=0;col<392;col++){
        int h=col<192?20:col<232?8:col<280?20:col<312?5:col<360?20:4;
        unsigned base=0x2425d8+4*(col*24+track_offset(h));
        if(ms2_word(base)!=lspc_vram[n*64] || ms2_word(base+2)!=lspc_vram[n*64+1])continue;
        int ok=1;
        while(ok<h && ms2_word(base+ok*4)==lspc_vram[n*64+ok*2] &&
                    ms2_word(base+ok*4+2)==lspc_vram[n*64+ok*2+1])ok++;
        if(ok>score){score=ok;best=h;if(ok==h)break;}
    }
    return best;
}
static int train_ring(int k,int ring){
    int phase=0,top=0,rows=0,agree=0;
    for(int j=0;j<32;j++){
        int n=ring+j,x=ms2_x(n),t=lspc_vram[0x8200+n];
        if(x<0||x>=320 || !(t&63)||(t&64)||(lspc_vram[0x8000+n]&4095)!=4095)continue;
        int origin=512-(t>>7)-(ring==33?16*track_offset(t&63):0);
        if(!agree){phase=x-16*j;top=origin;rows=t&63;}
        if(!((x-16*j-phase)&511) && !((top-origin)&511))agree++;
    }
    if(agree<10)return 0;
    EdgeMap *p=&planes[k];
    p->m=(MS2MapInfo){0};p->m.ring=ring;p->m.height=rows>32?32:rows;
    if(ring==33){
        p->m.height=24;
        for(int j=0;j<32;j++){
            int pos=(phase+j*16+128)&511;
            if(pos>=184 && pos<416)continue;
            track_rows[j]=track_shape(ring+j,rows);
            track_start[j]=track_offset(track_rows[j]);
        }
    }
    p->x=phase;p->y=top;p->live_ring=2;
    slot_for[ring]=k+1;return 1;
}
#include "latch.inc"
static void edge_prepare(void){
    memset(slot_for,0,sizeof slot_for);
    if(!ms2_p||ng_raw_wide||ng_screen_w<=320)return;
    const uint8_t *ram=bus_wram();
    /* The street splits the facade and pavement between two lists.
       Switch when the descriptor changes, even during a stationary blast. */
    MS2MapInfo street={0};
    int split=ms2_map_info(ms2_p,ram,1,&street) && street.map==0x21cdf0 && street.ring==33;
    for(int k=0;k<4;k++){
        if(ms2_dir32(ram+0xd5be + 44)==0xc82c4){
            if(k==2 && !ms2_dir32(ram+0xe644+44) && train_ring(k,1))continue;
            if(k==1 && ms2_dir_signed(ram+0xd5be + 48)!=0 && train_ring(k,33))continue;
            if(k==0 && (ms2_dir32(ram+0xc538+44)==0xc8318 || ms2_dir32(ram+0xc538+44)==0xc82b8)){
                /* At the engine handoff three sections share one ring.
                 * Use the actual slot x positions, even when a section
                 * contains deliberately empty columns. */
                int pred=ms2_dir_signed(ram+0xc538+28),phase=0,agree=0;
                int top=0;
                for(int j=0;j<32;j++){
                    int n=97+j,x=ms2_x(n),t=lspc_vram[0x8200+n];
                    int world=j+32*((x-pred-16*j+256)>>9);
                    if(x<0||x>=320||abs(x-world*16-pred)>24)continue;
                    if(!agree)phase=x-world*16;
                    if(x-world*16==phase)agree++;
                    if(world<260 && (t&63))top=-(t>>7);
                }
                if(agree>=12 && phase>=-4192){
                    EdgeMap *l=&planes[0];l->x=phase;l->y=top?top:-48;
                    l->m=(MS2MapInfo){0};l->m.ring=97;l->m.height=20;l->live_ring=3;
                    slot_for[97]=1;continue;
                }
            }
        }
        MS2MapInfo m;
        EdgeMap *p=&planes[k];
        if(!ms2_map_info(ms2_p,ram,k,&m)||m.map<0x21cdf0||m.map>=0x27b618)continue;
        if(m.map<0x224e2c && (ms2_town || !split || m.map==0x222010))continue;
        if(m.ring>349||m.bottom_row< -256||m.bottom_row>512)continue;
        /* During the pursuit the same 32 SCB columns are recycled
         * independently of the preceding static map. The hidden slots
         * retain their tiles even after their enable bits are cleared. */
        if(m.descriptor==0xcac82 && m.ring==177 && m.previous_x<=-5136){
            int phase=0,count=0;
            for(int j=0;j<32;j++){
                int n=m.ring+j,t=lspc_vram[0x8200+n],sx=ms2_x(n);
                if(t!=((176<<7)|33)||sx< -16||sx>319)continue;
                int world=j+32*((sx-m.previous_x-16*j+256)>>9);
                int anchor=sx-16*world;
                if(abs(anchor-m.previous_x)>24)continue;
                if(!count)phase=anchor;
                count+=anchor==phase;
            }
            if(count>=12){
                p->live_ring=1;p->x=phase;p->y=-304;p->m=m;p->layer.frame=0;
                slot_for[m.ring]=k+1;continue;
            }
        }
        p->live_ring=0;
        int predicted=m.previous_x;
        int top=512-m.previous_y-16*(m.bottom_row+1);
        int hits=0,checks=0,cols=0,dx[32],dy[32];
        for(int j=0;j<32;j++){
            int n=m.ring+j,t=lspc_vram[0x8200+n];
            if(!(t&63)||(t&64)||(lspc_vram[0x8000+n]&4095)!=4095)continue;
            int sx=ms2_x(n);
            if(sx< -16||sx>319)continue;
            int world=ext_world_column(j,sx,predicted);
            int col=map_column(&m,world),origin=sx-16*world;
            if((col<0 && m.descriptor!=0xcac82) ||
               !ext_pose_allowed(m.map,origin,m.map,predicted,24))continue;
            int start=((512-(t>>7)-top+8)&511)/16;
            int adjust=((512-(t>>7)-top+8)&15)-8;
            int h=(t&63)>32?32:t&63;
            /* At exactly half a tile the nearest row is ambiguous. Resolve
             * the two possible poses against actual VRAM before voting. */
            int ok=0,test=0,shift=adjust<0?-1:1;
            int best_hits=-1,best_test=0,best_shift=0;
            for(int candidate=0;candidate<=(m.descriptor==0xc7a5a?2:(abs(adjust)>=5));candidate++){
            ok=0;test=0;
            int offset=candidate==2?-shift:candidate*shift;
            for(int a=0;a<h;a++){
                int row=(start+a+offset)&31;
                row+=32*((128-top-row*16+256)>>9);
                if(row<0||row>=(int)m.height||top+row*16<0||top+row*16>240)continue;
                unsigned pos=city_cell(&m,world,row);if(!pos)continue;
                int addr=64*n+a*2;
                test++;
                ok+=ms2_word(pos)==lspc_vram[addr]&&ms2_word(pos+2)==lspc_vram[addr+1];
            }
            if(ok>best_hits){best_hits=ok;best_test=test;best_shift=offset;}
            if(ok==test)break;
            }
            ok=best_hits;test=best_test;adjust-=16*best_shift;
            checks+=test;hits+=ok;
            if(test&&ok*3>=test){
                dx[cols]=origin;dy[cols++]=top+adjust;
            }
        }
        /* Damage and moving parts replace more than half of the ship's
         * cells on some animation ticks. Require six aligned hull columns
         * and at least 40% of all cells before accepting that pose. */
        int hull=m.descriptor==0x154ca && m.map==0x260704 && m.ring==65;
        if(cols<3||hits<6||(hits*2<checks&&(!hull||hits*5<checks*2)))continue;
        int best=ext_consensus(dx,dy,cols,&p->x,&p->y);
        if(best<3||(hits*2<checks&&best<6))continue;
        ext_begin(&p->layer,m.map,m.ring,m.base_column,p->x,p->y,128,
                  ng_frame_start,NG_CLOCKS_PER_FRAME);
        p->m=m;
        slot_for[m.ring]=k+1;
        /* Cache the actual game tiles while visible, including damage states. */
        for(int j=0;j<32;j++){
            int n=m.ring+j,t=lspc_vram[0x8200+n],sx=ms2_x(n);
            if(!(t&63)||(t&64)||sx< -8||sx>311||(sx-p->x)%16)continue;
            int world=(sx-p->x)/16;
            if((world&31)!=j||map_column(&m,world)<0)continue;
            ExtStrip *strip=ext_strip(&p->layer,world,0,0);
            int h=(t&63)>32?32:t&63;
            int start=((512-(t>>7)-p->y+8)&511)/16;
            for(int a=0;a<h;a++){
                int row=(start+a)&31;
                row+=32*((128-p->y-row*16+256)>>9);
                if(row<0||row>=(int)m.height||p->y+16*row<0||p->y+16*row>240)continue;
                ext_store(strip,row,lspc_vram[n*64+a*2],lspc_vram[n*64+a*2+1]);
            }
        }
    }
    for(int k=0;k<4;k++){
        int ring=planes[k].m.ring;
        if(!ring||slot_for[ring]!=k+1)continue;
        for(int j=0;j<32;j++){
            edge_controls[k][j][0]=lspc_vram[0x8200+ring+j];
            edge_controls[k][j][1]=lspc_vram[0x8400+ring+j];
        }
    }
}
#include "start36.inc"
#include "start45.inc"
#include "storm_detail.inc"
static void edge_draw(EdgeMap *p,int line,uint32_t *pixels){
    int y=line-p->y;
    if(p->live_ring==2)y&=511;
    if(y<0 && p->m.descriptor==0xcac8e){
        int pad=(ng_screen_w-320)/2;
        for(int x=-pad;x<320+pad;x++){
            if(x>=8&&x<312)continue;
            unsigned c=temple_tex(0x256a58,16,(x-p->x)&511,y+96);
            if(c)pixels[pad+x]=s_pens[s_pal_bank][c];
        }
    }
    if(y<0||y>=(int)p->m.height*16)return;
    int r=y>>4,pad=(ng_screen_w-320)/2;
    for(int side=0;side<2;side++){
        int end=side?320+pad:8;
        for(int x=side?312:-pad;x<end;x++){
            int u=x-p->x,world=u>>4,col=map_column(&p->m,world);
            if(p->m.map==0x222610 && world>=128)col=124+(world&3);
            /* Extend the tunnel and drain entrances at the layer's own
             * phase. The pipes have a different period from the wall. */
            if(world<0 && world>=-3){
                if(p->m.map==0x26793c)col=world+24;
                if(p->m.map==0x275e74)col=world+(r<4?15:8);
                if(p->m.map==0x26977c)col=world+(r<10?12:r<16?32:8);
            }
            if(p->m.map==0x26793c && world>=120 && world<124){
                /* Brick jamb to the right of the exit. */
                int v=u-1920;
                int sx=1904+(v&15);
                unsigned ink=temple_tex(p->m.map,p->m.height,sx,y);
                if(ink)pixels[x+pad]=s_pens[s_pal_bank][ink];
                continue;
            }
            /* Carry the hangar wall and its loading platform past the
             * three blank padding columns. The deck repeats separately. */
            if(p->m.map==0x26caf4 && world>=240 && world<243)
                col=world-(r>=19?4:6);
            if(storm_detail(p,u,y,pixels+x+pad))continue;
            /* At the initial wipe the cave precedes the parallax sky. */
            if(p->m.map==0x279664 && u<0 && u>=-48){
                int d=-u,v=u+48,z=y;
                int lip=138-d/3;
                if(y<lip){
                    z=y+((138-y)*d)/640;
                }else if(y<lip+14){
                    v=(u+48)%12;
                    z=138+y-lip+(v>>2);
                }else{
                    v=(y<216?129:240)+u;
                    z=y+((y<218)?((218-y)*d)/210:0);
                }
                int c=temple_tex(p->m.map,p->m.height,v,z);
                if(c)pixels[x+pad]=s_pens[s_pal_bank][c];
                continue;
            }
            /* The airfield clouds are 30 columns wide. Continue the
             * storm gradient and preserve the eight-column flame cycle. */
            if(p->m.map==0x27ac48 && p->m.width==30){
                if(world>=30 && world<34){
                    col=world-8;
                }
                if(world<0 && world>=-4)col=world+(r>=9?8:4);
            }
            /* Underground lock. Columns 180..182 are blank padding. Continue
             * the ceiling's 12-column rhythm, masonry following the matching
             * column 159, and both animated water courses independently. */
            if(p->m.map==0x26977c && world>=180 && world<183)
                col=world-(r<8 ? 12 : r==15 ? 32 : r==16 ? 16 : 20);
            if(p->m.descriptor==0x531ba && r<14)continue;
            if(p->m.descriptor==0x531ae && r>=14 && slot_for[169])continue;
            // Continue the last street facade past the camera lock. Keep the
            // ground in its eight-column cycle and follow the wooden lintel.
            if(p->m.map==0x21cdf0 && world>=240){
                int q=u-3840;
                {
                    // Extend the two rails with separate perspective slopes.
                    // The crosspieces run diagonally between them.
                    if(y<63){
                        int top=28+(q+2)/5, bottom=42+q/9;
                        int v=y-top, lower=y-bottom;
                        int phase=(q+y+10)%22;
                        int sx=0,sy=0;
                        if(v>=0 && v<6){
                            sx=315+q%5;sy=28+v;
                        }else if(lower>=0 && lower<5){
                            sx=311+q%9;sy=42+lower;
                        }else if(v>=6 && lower<0 && phase>=10){
                            sx=phase==10?303:phase==11?304:308+phase%7;sy=37;
                        }else continue;
                        unsigned c=temple_tex(p->m.map,p->m.height,3520+sx,sy);
                        if(c)pixels[x+pad]=s_pens[s_pal_bank][c];
                        continue;
                    }
                    // The shadow, plaster and curb have different vanishing
                    // lines. Use only this wall, with no second shop front.
                    int v=3822+q%18,z=y;
                    if(y<88){
                        z-= (q+1)/4 + (3839-v)/7;
                        if(y>76)z+=((y-76)*(y-z))/12;
                        if(z<63)continue;
                    }else if(y<151){
                        v=3822+(q+(y/7)*4)%18;
                    }else if(y<197){
                        // Continue the small window jamb, then unbroken plaster.
                        int noise=((q*37+y*53+q*y*13)^(y>>1))&15;
                        v=q<2?3838+q:3800+((q+2*(y/5))%16);
                        if(y>=157 && y<=178 && q>1)v=3803+(q+2*(y/7))%12;
                        if(y>177 && y<192)v=3802+(q+noise/6)%16;
                    }else if(y<217){
                        v=3824+((q+(y>>2)*2)&15);
                        if(y>=210 && q>=13)z+=(q+3)/16;
                        if(z>216)z=216;
                    }else if(y<256 && q<40){
                        // The curb falls one pixel per 13 across the road.
                        // Pen indices retain palette fades and camera shake.
                        static const char paving[][41]={
                            "2232322232222222223232333333333333333333",
                            "3333333333333333333333333333333333333333",
                            "3333333333333333333333333333333333333333",
                            "3333333333333333333333333333333333333333",
                            "2232323323333333333333333333333333333333",
                            "3333333333332332232323233333333333333333",
                            "7777676799999933333333333323233232323233",
                            "7777777777777776767666999999333333333333",
                            "7777777777777777777777777777767667669999",
                            "9966676777777777777777777777777777777777",
                            "3333333999996667676777777777777777777777",
                            "2332323333333333333399996666777777777777",
                            "2222222232333233233333333333333999966667",
                            "2323232322222222222222323233323333333333",
                            "2222222223232323232322222222222222222323",
                            "3232322322223222322222323232323222222222",
                            "3333333333333333333323232323232322322323",
                            "2323233333333333333333333333333333333333",
                            "3333333333333332333333333333333333333333",
                            "3333333333333333333333434343333333333333",
                            "2323232323333333333333333333333333343434",
                            "3232322322222323232333333333333333333333",
                            "3333333333333333232222222323232323233333",
                            "3333434333333333333333333333333333333333",
                            "4444444444444343434343333333333333333333",
                            "4445444444445444444444444343433433333333",
                            "3444444444444444454555454444444444343434",
                            "3333333333434343444444444444445455455544",
                            "3433433333333333333333334343444444444444",
                            "4444444444343434343333333333333333334343",
                            "4545444444444444444444444343434333333333",
                            "5555555555556555555555454544444444444444",
                            "5545454555555555555555555555655655555555",
                            "4444444444444454545454545555555555555555",
                            "5555555545454544444444444444444454545454",
                            "5555555555555555555555554545454444444444",
                            "5656565655555555555555555555555555555555",
                            "6666666666666656565656555555555555555555",
                            "5555555565656566666666666666665656565656"
                        };
                        int base=temple_tex(p->m.map,p->m.height,3839,224)&~15;
                        pixels[x+pad]=s_pens[s_pal_bank][base+paving[y-217][q]-'0'];
                        continue;
                    }else{
                        v=3816+(q+2*(y/4))%24;
                    }
                    unsigned ink=temple_tex(p->m.map,p->m.height,v,z);
                    if(ink)pixels[x+pad]=s_pens[s_pal_bank][ink];
                    continue;
                }
            }
            if(start36(p,u,y,&pixels[x+pad]) || (u<0 && start45(p,u,y,&pixels[x+pad])))continue;
            if(temple_edge(p,u,y,&pixels[x+pad]))continue;
            unsigned tile,attr;
            int j=world&31;
            if(p->live_ring==3){
                if(world<240||world>=260){
                    int c=0;
                    if(world>=0 && world<240)c=temple_tex(0x23af10,16,u,y);
                    if(world>=267 && world<430)c=temple_tex(0x23eb10,10,u-4160,y-96);
                    if(c)pixels[x+pad]=s_pens[s_pal_bank][c];
                    continue;
                }
                int index=(97+j)*64+2*r;
                tile=lspc_vram[index];attr=lspc_vram[index+1];
            }else if(p->live_ring){
                int rr=p->live_ring==2?r:(((line-336)&511)>>4);
                if(p->live_ring==2 && p->m.ring==33){
                    rr-=track_start[j];
                    if(rr<0||rr>=track_rows[j])continue;
                }
                int index=(p->m.ring+j)*64+2*rr;
                tile=lspc_vram[index];attr=lspc_vram[index+1];
            }else{
                unsigned a=col<0?city_cell(&p->m,world,r):p->m.map+4*(col*p->m.height+r);
                if(!a)continue;
                tile=ms2_word(a);attr=ms2_word(a+2);
                const ExtCell *saved=ext_read(&p->layer,world,r);
                if(saved){tile=saved->tile;attr=saved->attr;}
            }
            ext_draw(ext_view(ng_screen_w,304),pixels,x+pad,s_spr,s_spr_tiles_mask,
                     tile,attr,u,y,lspc_animation_enabled(),lspc_anim_counter,s_pens[s_pal_bank]);
            parked45(p,u,y,&pixels[x+pad]);
        }
    }
}


/* Hand off only after the directory layer has matched live VRAM. */
static void ms2_resolve_layers(void){
    if(!ms2_p || ng_raw_wide || ng_screen_w<=320 || ms2_town)return;
    for(int k=0;k<4;k++){
        const EdgeMap *live=&planes[k];
        int ring=live->m.ring;
        if(!ring || slot_for[ring]!=k+1 || live->live_ring)continue;
        for(int i=0;i<3;i++){
            MS2Plane *fit=ms2_plane+i;
            if(fit->valid && ext_owned(&live->layer,fit->map,ng_frame_start))fit->valid=0;
        }
    }
}
