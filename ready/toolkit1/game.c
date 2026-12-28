/* From metalslug by sp00nznet (MIT). Modified by deaconblue5 for GunRun, December 2026. */
/*
 * game.c — the Metal Slug (NGH-201) ROM set, shared by the player and the
 * generator so both load the program identically.
 */
#include "game.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Runtime operands for NGH-201. Only the extended launchers opt in.
 * Preserve the original offscreen padding relative to the outer edge. */
#define BOUNDS(X) \
    /* Sprite submission uses wrapped 9-bit X in bits 7-15. */ \
    X(0x5aaf8, 0xf800, -128, 0) X(0x5ab00, 0xa000, 128, 0) \
    X(0x5ab7e, 0xf800, -128, 0) X(0x5ab86, 0xa000, 128, 0) \
    X(0x5ac06, 0xf800, -128, 0) X(0x5ac0e, 0xa000, 128, 0) \
    X(0x5ac9a, 0xf800, -128, 0) X(0x5aca2, 0xa000, 128, 0) \
    X(0x5adc0, 0xf800, -128, 0) X(0x5adc8, 0xa000, 128, 0) \
    X(0x5aef2, 0xf800, -128, 0) X(0x5aefa, 0xa000, 128, 0) \
    X(0x5b02c, 0xf800, -128, 0) X(0x5b034, 0xa000, 128, 0) \
    X(0x5b172, 0xf800, -128, 0) X(0x5b17a, 0xa000, 128, 0) \
    /* Both players stop 15 px inside either Extended edge, as in MS2. */ \
    X(0x28082, 30, -1, -15) X(0x28098, 279, 1, 26) \
    /* Additional active and inactive object gates. */ \
    X(0x8d190, 0, -1, -16) X(0x8d19a, 320, 1, 16) \
    X(0x8d1b0, 320, 1, 0) X(0x8d1ba, 0, -1, 0) \
    X(0x8d1f4, -32, -1, 0) X(0x8d1fe, 320, 1, 16) \
    X(0x8d214, 320, 1, 0) X(0x8d21e, 0, -1, 0) \
    X(0x8d278, 320, 1, 0) X(0x8d282, 0, -1, 0) \
    X(0x6e8e2, 320, 1, 16) X(0x83c4e, 320, 1, 16) \
    /* The stage list's enemies, bosses and holders and the positional script are NOT widened: what the game creates, */ \
    /* when and where is the original's (early or moved enemies could be lost and hold a camera stop). */ \
    /* object bounds, including per-object extents */ \
    X(0x2894a, 0, -1, -16) X(0x2894e, 320, 1, 16) \
    /* Leave the shared scripted entry and exit tests at their native bounds. */ \
    /* unsigned range checks for moving objects */ \
    X(0x51594, 16, 1, 0) X(0x51598, 352, 2, 0) \
    X(0x5a620, 16, 1, 0) X(0x5a624, 352, 2, 0) \
    X(0x4344c, 48, 1, 0) X(0x43450, 416, 2, 0) \
    X(0x4a364, 32, 1, 0) X(0x4a368, 384, 2, 0) \
    X(0x48ade, -32, -1, 0) X(0x48af2, 352, 1, 0) \
    /* The generic "still on screen" window, 0..320, of shots and much else (5dd56). */ \
    X(0x5dd76, 0, -1, -16) X(0x5dd7a, 320, 1, 16) \
    /* How far right the stage list makes its next piece: stage_list() sets it for every piece. */ \
    X(0x969e8, 320, 0, 0) X(0x96a34, 320, 0, 0)
#define LIVE(a,v,m,b) a,
static const uint32_t live[] = { BOUNDS(LIVE) 0 };
#define SITE(a,v,m,b) {a,(uint16_t)(v),m,b},
static const struct { size_t offset; uint16_t expected; int factor, bias; } sites[] = { BOUNDS(SITE) };
static unsigned read_word(const uint8_t *p) {
    return ((unsigned)p[0]<<8)|p[1];
}

/* Follow the command lengths used by the script walker at 0x446b6.
 * Children of groups, random choices and timers are never rescheduled. */
static size_t command_end(const uint8_t *rom, size_t pos, size_t limit, unsigned depth) {
    if (depth>16 || pos+4>limit) return limit;
    int op=rom[pos];
    if (op==0) return pos+18;
    if (op==1) return command_end(rom,pos+10,limit,depth+1);
    if (op==2 || op==3) {
        pos+=4;
        while (pos<limit && rom[pos]!=op+11)
            pos=command_end(rom,pos,limit,depth+1);
        return pos+2;
    }
    if (op==4 || op==10 || op==11) {
        pos+=6;
        for (int n=op==11?3:2;n;n--) pos=command_end(rom,pos,limit,depth+1);
        return pos;
    }
    return op<12 ? pos+4 : limit;
}

/* Harmless things come in at the wide picture's edge instead of the old one (Extended only): parked cars, barrels,
 * crates, animals, items, prisoners. Only kinds that no camera stop can wait for: the script marks each of them as
 * not counted (bit 4), and none has code that holds the screen (the clearing of 10E39A; so not 102, fd, 1d, 37, ...).
 * Soldiers, vehicles, gun positions and everything counted keep the original moment and place: moving those early
 * locked Mission 4.
 * The entry fires `shift` pixels of camera earlier and, where its x is counted from the screen, stands as much further
 * right: the same place in the level. In the script it may go in front of plain entries, never of a stop, wait, timer or
 * condition. */
static int harmless(int type) {
    static const int kinds[]={0x91,0x93,0x96,0xac,0xad,0xc0,0xcf,0x103,0x104,0x105,0x106,0x109,0x10e,0x11c,0x11d,
                              0x122,0x123,0x125,0x12d,0x12f,0x136,0x137,
                              /* street lamps (ba, bb), birds, fish rack, board, other props and the food variants */
                              0x3e,0xa1,0xa2,0xa3,0xb6,0xb7,0xba,0xbb,0xe5,0xe6,0x124,
                              0x126,0x127,0x12b,0x12c,0x12e,0x130,0x131,0x132,0x133,0x134,0x135,0x138,0x139,0x13a,0x13b};
    for (size_t i=0;i<sizeof kinds/sizeof *kinds;i++) if (kinds[i]==type) return 1;
    return 0;
}
static int early_ok(const uint8_t *p,int trigger) {
    int x=(int16_t)read_word(p+6),at=p[1]&0x80 ? x : x-trigger;
    return p[0]==0 && (p[1]&0x50)==0x10 && harmless(read_word(p+4)) && at>=300 && at<=372;
}
static void put_word(uint8_t *p,int v) { p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v; }
static int early_things(uint8_t *rom,size_t size,int margin) {
    enum { MOST=2048 };
    static struct { size_t at,len; int trigger,op,wall; } c[MOST];
    int total=0,full=0;
    if (size<0x100000) return 0;
    for (int i=0;i<6;i++) {
        const uint8_t *entry=rom+0x44266+4*i;
        size_t pos=((size_t)read_word(entry)<<16)|read_word(entry+2);
        size_t limit=((size_t)read_word(entry+4)<<16)|read_word(entry+6);
        if (pos<0xe8000 || limit>0x100000 || pos>=limit) continue;
        int n=0,timed=0;
        while (n<MOST && pos+4<=limit && rom[pos]<12 && read_word(rom+pos+2)!=65535) {
            size_t next=command_end(rom,pos,limit,0);
            if (next>limit || next<=pos) break;
            int op=rom[pos],type=read_word(rom+pos+4);
            if (op==5 || op==6) timed=1;
            /* what nothing may be moved in front of: stops, waits, timers, conditions, and the entries that ahead.inc
             * knows by their address */
            int wall=timed || (op!=0 && op!=2 && op!=3) || (op==0 && (type==0x100 || type==0x10f));
            if (op==8) timed=0;
            c[n].at=pos;c[n].len=next-pos;c[n].trigger=read_word(rom+pos+2);c[n].op=op;c[n].wall=wall;n++;
            pos=next;
        }
        for (int k=0;k<n;k++) {
            uint8_t *p=rom+c[k].at;
            int trigger=c[k].trigger,ok=0;
            if (c[k].wall) continue;
            if (c[k].op==0) ok=early_ok(p,trigger);
            else if (c[k].op==3) {                              /* one of several is picked: all must be harmless */
                size_t end=c[k].at+c[k].len,e=c[k].at+4;
                for (ok=1;ok && e<end && rom[e]!=14;e=command_end(rom,e,end,1)) ok=early_ok(rom+e,trigger);
                if (e==c[k].at+4) ok=0;
            }
            if (!ok) continue;
            /* The script is read in order, so the entry goes in front of the plain ones that fire later than it now does. */
            uint8_t own[1024];size_t len=c[k].len;
            int j=k,want=trigger-margin;
            while (len<=sizeof own && j>0 && !c[j-1].wall && c[j-1].trigger>want) j--;
            int now=j>0 && c[j-1].trigger>want ? c[j-1].trigger : want;
            if (now<0) now=0;
            int shift=trigger-now;
            if (shift<=0) continue;
            if (c[k].op==0) { if (p[1]&0x80) put_word(p+6,read_word(p+6)+shift); }
            else for (size_t end=c[k].at+c[k].len,e=c[k].at+4;e<end && rom[e]!=14;e=command_end(rom,e,end,1))
                if (rom[e+1]&0x80) put_word(rom+e+6,read_word(rom+e+6)+shift);
            put_word(p+2,now);
            if (j<k) {
                size_t to=c[j].at;
                memcpy(own,p,len);memmove(rom+to+len,rom+to,c[k].at-to);memcpy(rom+to,own,len);
                for (int q=k;q>j;q--) { c[q]=c[q-1];c[q].at+=len; }
                c[j].at=to;c[j].len=len;c[j].op=rom[to];c[j].wall=0;c[j].trigger=now;
            } else c[k].trigger=now;
            total++;full+=shift==margin;
        }
    }
    fprintf(stderr,"%d of them by the whole margin.\n",full);
    return total;
}

#ifdef MSLUG_HAVE_RECOMP
#include <neogeorecomp/bus.h>
static int left_margin, camera_still;
static uint8_t *live_rom;

/* The stage list (96b9c, eight lists of 20-byte pieces at fixed places in the level): lampposts, wreck parts, houses,
 * bridges. The game makes the next piece when it is 320 pixels from the screen's left side; scenery and breakable things
 * come in one margin earlier. These keep the original moment: all that can hold the screen (10E39A), all that makes
 * counted objects, and the bosses' pieces. */
static int stage_piece_waits(uint32_t handler) {
    static const uint32_t k[]={0x4e512,0x53306,0x53f96,0x54282,0x5447e,0x54c0e,0x54cf2,0x54d12,0x54d32,0x54d52,0x54d72,
                               0x834a4,0x84396,0x877d4,0x893ac,0x89e8e,0x8a006,0x8a10c,0x8a74e};
    for (size_t i=0;i<sizeof k/sizeof *k;i++) if (k[i]==handler) return 1;
    return 0;
}
static uint32_t live_long(size_t a) { return ((uint32_t)read_word(live_rom+a)<<16)|read_word(live_rom+a+2); }
static void stage_list(uint32_t obj) {
    if (obj<0x100000 || obj>=0x10ff00 || obj&1) return;     /* the reader lives outside the object table */
    const uint8_t *o=bus_wram()+(obj-0x100000);
    uint32_t h=((uint32_t)read_word(o)<<16)|read_word(o+2);
    if (!(h>=0x96800 && h<0x969c2) && !(h>=0x8cec0 && h<0x8d190)) return;   /* the objects that read the list */
    size_t at=live_long(0x96b9c+4*(o[0x21]>7 ? 7 : o[0x21]))+read_word(o+0x70);
    int far=320;
    if (at>=0x96bbc && at+20<=0x97720 && read_word(live_rom+at)!=65535 && !stage_piece_waits(live_long(at+6)))
        far+=left_margin;
    live_rom[0x969e8]=live_rom[0x96a34]=far>>8; live_rom[0x969e9]=live_rom[0x96a35]=(uint8_t)far;
}

/* While a thing is made it marks its own ground in the collision map (43fac), and leaves out all columns further right
 * than x 392, because the level's own ground is still to be filled in there. For things that come in early those
 * columns are kept here and marked as soon as they are that near. */
static struct { int x,y,value; } ground_late[2048];
static int ground_n;
void ms1_ground(uint32_t obj,uint32_t list) {
    if (!left_margin || obj<0x100440 || obj>=0x106e00) return;
    int x=(int16_t)bus_peek16(obj+0x22)+(int16_t)bus_peek16(list),y=(int16_t)bus_peek16(obj+0x24)+(int16_t)bus_peek16(list+2);
    int cols=bus_peek16(list+4),rows=bus_peek16(list+6);
    if (cols<1 || cols>64 || rows<1 || rows>64 || x+8*(cols-1)<=392 || x>392+left_margin) return;
    int ox=(int16_t)bus_peek16(0x106f70)+16*bus_peek16(0x106f8e),oy=(int16_t)bus_peek16(0x106f74)+16*bus_peek16(0x106f90);
    for (int c=0;c<cols;c++) if (x+8*c>392) for (int j=0;j<rows && ground_n<2048;j++) {
        uint32_t at=list+8+c*rows+j; int v=bus_peek16(at&~1u);
        ground_late[ground_n].x=x+8*c+ox; ground_late[ground_n].y=oy-(y-8*j);
        ground_late[ground_n++].value=at&1 ? v&255 : v>>8;
    }
}
static void ground_arrives(void) {
    static int was;
    int ox=(int16_t)bus_peek16(0x106f70)+16*bus_peek16(0x106f8e),n=0;
    if (abs(ox-was)>64) ground_n=0;                          /* another place */
    was=ox;
    for (int i=0;i<ground_n;i++) {
        int x=ground_late[i].x,y=ground_late[i].y;
        if (x-ox>392) { ground_late[n++]=ground_late[i]; continue; }
        bus_wram()[0x6fe8+((x&0x1f0)<<3)+((y&0x1f8)>>2)+((x&8)>>3)]=(uint8_t)ground_late[i].value;
    }
    ground_n=n;
}

/* A counted enemy must not survive at a place where the original would have removed it: there it can stand unseen
 * (below the track in Mission 2) and hold a camera stop for good.
 *  - The generic window 5dd56, widened for the player's shots, is always the original one for counted objects.
 *  - Once the camera has stood for two seconds, so are all other windows that remove objects.
 * Drawing, the player's limits and everything not counted keep the wide ones.
 * Called by exec.c before each block with the current object (A6). */
void ms1_window(uint32_t obj) {
    static int now;
    if (!left_margin) return;
    stage_list(obj);
    int counted = obj >= 0x100440 && obj < 0x106e00 && (bus_wram()[obj - 0x100000 + 0x12] & 2);
    int state = !counted ? 0 : camera_still >= 120 ? 2 : 1;
    if (state == now) return;
    for (size_t i=0; i<sizeof sites/sizeof sites[0]; i++) {
        size_t a=sites[i].offset;
        if (a==0x28082 || a==0x28098 || a==0x969e8 || a==0x96a34 || (a>=0x5aaf8 && a<=0x5b17a)) continue;
        int from = a==0x5dd76 || a==0x5dd7a ? 1 : 2;
        if ((state>=from) == (now>=from)) continue;
        uint16_t v=(uint16_t)(sites[i].expected+(state>=from ? 0 : left_margin*sites[i].factor+sites[i].bias));
        live_rom[a]=v>>8; live_rom[a+1]=(uint8_t)v;
    }
    now = state;
}

/* Fill only the unused negative columns of the opening collision
 * ring (43f02). Other maps can legitimately start over empty space.
 * The snowfield already starts inside its collision map. */
static void entrance_floor(void) {
    static uint32_t last;
    uint32_t cam=((uint32_t)bus_peek16(0x106f50)<<16)|bus_peek16(0x106f54);
    camera_still=cam==last ? camera_still+1 : 0; last=cam;
    if (left_margin) ground_arrives();
    if (!left_margin || bus_peek16(0x106f7a)!=9 ||
        !(bus_peek16(0x106f78)&0x100)) return;
    switch (bus_peek16(0x106f7c)) {
        case 0x1940: case 0x21f2: case 0x2728: case 0x34b6: case 0x373a: break;
        default: return;
    }
    int x=(int16_t)bus_peek16(0x106f70);
    if (x<0 || x>=left_margin) return;
    int first=bus_peek16(0x106f8e)&31;
    uint8_t *ring=bus_wram()+0x6fe8;
    for (int d=1;16*(d-1)<left_margin-x;d++)
        memcpy(ring+128*((first+32-d)&31),ring+128*first,128);
}
#endif

static void extended(uint8_t *rom, size_t size, int width) {
    /* Test-only start override. Use the game's own stage entry in the
     * first script slot. The internal order swaps Missions 3 and 4. */
#ifdef QA
    const char *test = getenv("MS_TEST_MISSION");       /* the test driver also starts Original there */
#else
    const char *test = width>320 ? getenv("MS_TEST_MISSION") : NULL;
#endif
    if (test && test[0]>='1' && test[0]<='6' && !test[1] && size>=0xd32) {
        const int index[]={0,1,3,2,4,5};
        int idx=index[test[0]-'1'];
        size_t off=0xc8e + 32*idx;
        if (rom[0xc90]==0x19 && rom[0xc91]==0x22 &&
            (rom[off+2]*256+rom[off+3])==0x1922+30*idx) {
            if (idx) memcpy(rom+0xc8e,rom+off,4);
            fprintf(stderr,"Test start mission %c\n",test[0]);
        }
    }
#ifdef MSLUG_HAVE_RECOMP
    left_margin=0;
#endif
    const char *mode = getenv("MSLUG_EXTENDED");
    if (!mode || mode[0]!='1' || (width!=400 && width!=360)) return;
    int margin=(width-320)/2;
    for (size_t i=0; i<sizeof sites/sizeof sites[0]; i++) {
        size_t a=sites[i].offset;
        if (a+1>=size || (rom[a]*256+rom[a+1])!=sites[i].expected) {
            fprintf(stderr,"Unsupported game revision at %zx. Extended bounds disabled.\n",a);
            return;
        }
    }
    for (size_t i=0; i<sizeof sites/sizeof sites[0]; i++) {
        size_t a=sites[i].offset;
        uint16_t v=(uint16_t)(sites[i].expected+margin*sites[i].factor+sites[i].bias);
        rom[a]=v>>8; rom[a+1]=(uint8_t)v;
    }
    /* The scenery handler at 4d70c retires a strip when its anchor
     * passes the negative extent at +10. Allow the last tile to clear
     * the wider viewport, including its inset from that anchor. */
    if (size>=0x100000 && read_word(rom+0x96b9e)==0x6bbc) {
        for (unsigned i=0;i<8;i++) {
            const uint8_t *entry=rom+0x96b9c+4*i;
            size_t p=((size_t)read_word(entry)<<16)|read_word(entry+2);
            size_t end=i==7 ? 0x97720 : (((size_t)read_word(entry+4)<<16)|read_word(entry+6));
            if (p<0x96bbc || end>0x97720) continue;
            for (;p+20<=end && read_word(rom+p)!=65535;p+=20) {
                if (read_word(rom+p+6)!=4 || read_word(rom+p+8)!=0xd70c) continue;
                unsigned extent=read_word(rom+p+10)+margin+24;
                rom[p+10]=extent>>8;
                rom[p+11]=extent;
            }
        }
    }
#ifdef MSLUG_HAVE_RECOMP
    left_margin=margin;
    live_rom=rom;
#endif
    int early=early_things(rom,size,margin);
    fprintf(stderr,"Extended view.  Margin %d, %d harmless things come in at the wide edge.\n",margin,early);
}


/* MAME set "mslug". The 2 MB P ROM holds the banked half first; the fixed
 * $000000 half is its second MB. Both are stored byte-swapped. */
const ng_game_t k_mslug = {
#ifdef MSLUG_HAVE_RECOMP
    .before_frame = entrance_floor,
#endif
    .patch = extended, .live_words = live,
    .name = "mslug",
    .title = "Metal Slug - Super Vehicle-001",
    .prom_size = 0x200000,
    .prom = {
        {"201-p1.p1", 0x100000, 0x000000, 0x100000, 1},
        {"201-p1.p1", 0x000000, 0x100000, 0x100000, 1},
    },
    .crom_size = 0x1000000,
    .crom_pairs = {
        {"201-c1.c1", "201-c2.c2"},
        {"201-c3.c3", "201-c4.c4"},
    },
    .srom = "201-s1.s1",
    .m1 = "201-m1.m1",
    .vrom = {"201-v1.v1", "201-v2.v2"},
};
