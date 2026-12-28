/* Temple entrance and stairwell. All geometry is in the matched plane's
 * coordinate space. Palette lookup preserves fades and day/night effects. */
static unsigned temple_tex(unsigned base,int height,int x,int y){
    if(x<0||y<0||y>=height*16)return 0;
    unsigned a=base+4*((x>>4)*height+(y>>4));
    unsigned tile=ms2_word(a),attr=ms2_word(a+2);
    tile|=(attr&0xf0)<<12;
    if(lspc_animation_enabled()){
        if(attr&8)tile=(tile&~7u)|(lspc_anim_counter&7);
        else if(attr&4)tile=(tile&~3u)|(lspc_anim_counter&3);
    }
    int tx=(x&15)^((attr&1)?15:0),ty=(y&15)^((attr&2)?15:0);
    int ink=s_spr[((tile&s_spr_tiles_mask)<<8)+16*ty+tx];
    return ink?16*(attr>>8)+ink:0;
}
/* Keep the bevel and the 32-pixel sloping slab joints in phase.
 * The rear end of a joint starts in the shadow of the original cut. */
static unsigned tower_slab(const EdgeMap *p,int u,int y){
    int source=u<208?208+((u-208)&31):u;
    int x=u-168,h=y-1040;
    if(x<40 && h>=135 && h<=172){
        /* Follow the shadow at the back of the tread along its actual
         * downward-right slope. Move the previous bevel four pixels
         * inwards to leave room for its highlight before the join. */
        if(h<=147 && x>=h-106 && x<=h-100){
            int sx=x+146-h;
            if(sx>=40 && sx<=46)
                return temple_tex(p->m.map,p->m.height,168+sx,1190);
        }
        int edge=h-134;
        if(h>=144 && x<=edge){
            // The first four pixels previously wrapped to the trailing
            // bevel at 236..239, leaving a clipped second joint.
            source=x<4 ? 212+x : 208+((x-4)&31);
        }
        if(h>=144 && x>edge){
            int span=h-148;
            if(span<1)span=1;
            if(span>10)span=10;
            int shade=(40-x)+(h&1);
            if(shade>span)shade=span;
            int inset=(x*7+h*3+x*h)%shade;
            source=208+inset;
            if(h<150 && x<38-(150-h))source=208+((x+4)&15)+12;
        }
        if(h<144 && x<40)source=208+((x+4)&15)+12;
    }
    return temple_tex(p->m.map,p->m.height,source,y);
}
static int temple_edge(const EdgeMap *p,int u,int y,uint32_t *pixel){
    if(p->m.descriptor==0xc7a5a && u>=944 && y>=1328 && y<1488){
        unsigned c=temple_tex(p->m.map,p->m.height,912+((u-944)%32),y);
        if(c)*pixel=s_pens[s_pal_bank][c];
        return 1;
    }
    /* M2 upper landing, camera x=496. The original frieze has different
       phases on the two steps. The complete upper run matches the last
       twelve source pixels at (-176,-32); the lower at (-128,0).
       Sample those exact slabs, including diagonals and carved faces. */
    if(p->m.descriptor==0xc7a5a && u>=816 && u<856 && y>=916 && y<1016){
        unsigned c=y<964?temple_tex(p->m.map,p->m.height,u-176,y-32):
                         temple_tex(p->m.map,p->m.height,u-128,y);
        if(c)*pixel=s_pens[s_pal_bank][c];
        return 1;
    }
    /* This eight-pixel fragment belongs to a distant shaft. Keep the
       parallax wall visible at the last column of the upper landing. */
    if(p->m.descriptor==0xc7a5a && u>=848 && u<856 && y>=1024 && y<1088 && p->x>=-496)return 1;
    /* The background ends 32 pixels early. Continue the stone rim in
       the backing plane's coordinates, with the lower edge rising 1:8. */
    if(p->m.map==0x237970 && u>=576 && u<608 && y>=576 && y<896){
        int x=u-576;
        int src=528-16+(x&15),v=y;
        if(y<688){
            int jitter=((x*43+y*23+x*y*11)^(y+x*13))&7;
            src=527-jitter;
            if(y<650)src=512+((x+3*y)&15);
            else if(y>=657 && y<674){
                int shift=(528+x-src)/3;
                if(shift>y-657)shift=y-657;
                if(shift>674-y)shift=674-y;
                v-=shift;
            }
        }else if(y>=784){
            v+=(528+x-src)/8;
            if(y>826){src=504+((x+5)%24);v=y+(528+x-src)/8;}
        }
        unsigned c=temple_tex(p->m.map,p->m.height,src,v);
        if(c)*pixel=s_pens[s_pal_bank][c];
        return 1;
    }
    if(p->m.descriptor==0xc7a5a && u>=168 && u<208 && y>=1168 && y<1232){
        unsigned c=tower_slab(p,u,y);
        if(c)*pixel=s_pens[s_pal_bank][c];
        return 1;
    }
    if(p->m.descriptor==0xc7a5a && u>=216 && u<256 && y>=1952 && y<2032){
        unsigned c=(y>=1970 && y<=1996)?tower_slab(p,u-32,y-784):
            temple_tex(p->m.map,p->m.height,u+(u<224?64:32),y);
        if(c)*pixel=s_pens[s_pal_bank][c];
        return 1;
    }
    // The mine's stationary prop layer ends at column 64. Its
    // following columns are unrelated artwork with a different palette.
    // Let the scrolling 51-row terrain continue into the right margin.
    if(p->m.map==0x22e9b0 && u>=1024)return 1;
    if(p->m.map==0x2260a0 && u>=2720 && u<2752){
        int x=u-2720;
        // The tomb map ends in two blank columns. Follow the shadow
        // behind the jamb, then the sand slope and the stone lintel.
        int v=2714+x%6,z=y;
        if(y>=178 && y<200){
            v=2712+(x&7);
            z-=(u-v)/8;
        }else if(y>=200 && y<239){
            v=2718+(x&1);
            z-=x/4;
        }else if(y>=239){
            v=2711+x%9;
            z-=(u-v)/6;
        }
        unsigned c=temple_tex(p->m.map,p->m.height,v,z);
        if(c)*pixel=s_pens[s_pal_bank][c];
        return 1;
    }
    int pal=0;
    if(p->m.map==0x2259f0 && u<0 && u>=-48){
        pal=temple_tex(0x2259f0,8,u+320,y);
    }else if(p->m.map==0x224e2c && u<0 && u>=-48){
        int d=-u;
        int noise=((d*33+y*57+d*y*3)^((d+y)*9))&63;
        if(y<118+d/5)return 1;
        if(y<141-d/4){
            pal=0x2d0+(y<124+d/6?8:(noise<35?7:6));
        }else if(y<177-d/4){
            /* Continue broken rubble into a sloping stone face. */
            int edge=y-142+d/4;
            int face=d+edge/3;
            int l=face<4?4:face<8?5:face<15?7:face<21?6:face<36?5:7;
            if(noise<14)l--;
            if(edge<2)l=3;
            if(y>173-d/4)l=8;
            if(face==10 || (face==32 && edge>9))l=8;
            pal=0x270+l;
        }else{
            /* Pitch the path down to its lower chipped edge. */
            int z=y-177+d/4;
            int ink=z<3?8:z<6?6:z<10?2:z<17?3:z<27?4:z<37?5:z<49?6:8;
            if(noise<15 && ink>1)ink--;
            if(noise>53 && ink<8)ink++;
            if(z>6 && z<27 && ((d*3+z*2)%53==0))ink=2;
            if(z>34 && z<46 && d+z/2==40)ink=8;
            pal=0x270+ink;
        }
    }else if(p->m.map==0x224e2c && u>=256 && u<640 && y>=192){
        pal=temple_tex(0x225db0,4,u,y-192);
    }else if(p->m.map==0x224e2c && u>=640){
        int x=u-640;
        if(y<64){
            /* Continue the upper obelisk in shadow, tapering the lit edge. */
            int face=23+(y>>4);
            if(x<=face){
                int ramp=y+(x&1)*2;
                pal=0x2a0+(ramp<33?6:ramp<44?5:ramp<55?4:3);
                if(x>=face-2)pal=0x2a6;
            }else pal=temple_tex(0x2259f0,8,x+206,y);
        }else if(y<203-x/5){
            /* Chipped masonry, dark faces and narrow mortar joints. */
            int v=y-64+x/3;
            int seam=(v+1)%18;
            int d=(x+((v+1)/18%2?10:3))%27;
            int noise=((x*77+y*31+x*y*7)^((x+y)*19))&63;
            pal=0x278;
            if(x>=6){
                if(seam==0||d==0)pal=0x279;
                else if(seam==1||d==1)pal=0x277;
                else if(noise<6)pal=0x277;
                if(x>30 && seam>=2 && d>=2 && noise<31)pal=0x277;
            }
            if(y==64)pal=0x275;
            if(y>198-x/5)pal=0x279;
        }else{
            int ground=temple_tex(0x225db0,4,416+x,y-192);
            pal=ground?ground:0x27d;
        }
    }else if(p->m.map==0x2260a0 && u<0){
        int v=y-576;
        if(u< -48)return 1;
        if(v-u<109 && v>=0){
            int step=u<-32?64:32;
            pal=temple_tex(0x2260a0,51,u+step,y+step);
        }else{
            int d=-u, z=v+d;
            int noise=((d*53+v*71+d*v*5)^((d+v)*9))&63;
            int ink=z<116?6:z<128?7:z<147?8:9;
            if(z>104 && noise<27 && ink>6)ink--;
            if(z>142 && z<196 && d>9 && v>104){
                int a=d-(176-v)/5;
                if(a>=3&&a<=5)ink=7;
                if(a==6 || a==21)ink=6;
                if(a>6&&a<21)ink=noise>15?8:7;
            }
            /* Close the barrel rim and its metal hoops against the wall. */
            if(v>=144&&v<200&&d<=4){
                int cap=v-144;
                if(cap<6 && (d==1||cap>=d-1)){
                    ink=cap==d-1?4:cap==5?7:5;
                }else if(cap>=6 && cap<54 && d<4){
                    ink=d==3?9:d==2?8:7;
                    if(cap==16 || cap==20 || cap==40)ink=6;
                    if(cap==17 || cap==21 || cap==41)ink=8;
                }
            }
            if(v>=197-d/4){
                int floor=v-197+d/4;
                ink=floor<5?8:floor<10?7:8;
                if(noise<14)ink--;
                if(floor>19||noise>48)ink=9;
            }
            pal=0x160+ink;
        }
    }else return 0;
    if(pal)*pixel=s_pens[s_pal_bank][pal];
    return 1;
}

