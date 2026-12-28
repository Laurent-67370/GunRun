/* From neogeorecomp by sp00nznet and Danilo P. da Silva's version of it (MIT). Modified by deaconblue5 for GunRun, December 2026. */
/*
 * video.c â€” palette RAM and the per-scanline renderer.
 *
 * The frame loop calls video_render_line() as each visible line (vpos
 * 16..239) is reached, so mid-frame VRAM or palette changes made from the
 * timer IRQ land on the right lines.
 *
 * Sprites follow the LSPC: 381 sprites per frame and at most 96 per line,
 * with later sprites drawn over earlier ones. A sprite with the sticky bit
 * set in SCB3 continues the previous one (same Y, height and vertical
 * shrink; X advanced by the previous width). Vertical shrink goes through
 * the L0 ROM (000-lo.lo): indexed by shrink value and line, it gives the
 * tile and row to fetch. Horizontal shrink drops pixels in a fixed order.
 *
 * C ROM tiles are 16x16, 128 bytes once the odd/even ROMs are interleaved,
 * right half first; they are decoded to one byte per pixel at load time.
 */
#include "ng_internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static uint16_t s_palram[2][0x1000];
static uint32_t s_pens[2][0x1000];
static int      s_pal_bank, s_shadow;
void pal_shadow(int on){s_shadow=!!on;}

static uint8_t *s_spr;          /* decoded sprites: 256 bytes per tile */
static uint32_t s_spr_tiles_mask;
static uint8_t *s_fix_cart, *s_fix_bios;
static size_t   s_fix_cart_tiles;
static int      s_fix_use_bios = 1;
static uint8_t  s_zoom_rom[0x10000];

/* Which of a tile's 16 pixels survive horizontal shrink value n (n+1 of them). */
static const uint8_t s_zoom_x[16][16] = {
    {0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0},
    {0,0,1,0,1,0,0,0,1,0,0,0,1,0,0,0},
    {0,0,1,0,1,0,0,0,1,0,0,0,1,0,1,0},
    {0,0,1,0,1,0,1,0,1,0,0,0,1,0,1,0},
    {0,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0},
    {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0},
    {1,0,1,0,1,0,1,0,1,1,1,0,1,0,1,0},
    {1,0,1,1,1,0,1,0,1,1,1,0,1,0,1,0},
    {1,0,1,1,1,0,1,0,1,1,1,0,1,0,1,1},
    {1,0,1,1,1,0,1,1,1,1,1,0,1,0,1,1},
    {1,0,1,1,1,0,1,1,1,1,1,0,1,1,1,1},
    {1,1,1,1,1,0,1,1,1,1,1,0,1,1,1,1},
    {1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

/* ---- palette ---- */

/* MiSTer neogeo.sv R6/G6/B6 to R8/G8/B8, before scaler and shadow. */
static unsigned expand_channel(int channel,int dark){
    int v=2*channel+(channel>>4)-dark;
    return v<0 ? 0u : (unsigned)((v<<2)|((v>>3)&3));
}
static uint32_t color_to_argb(uint16_t w) {

    int dark = (w >> 15) & 1;
    int r = ((w >> 7) & 0x1E) | ((w >> 14) & 1);
    int g = ((w >> 3) & 0x1E) | ((w >> 13) & 1);
    int b = ((w << 1) & 0x1E) | ((w >> 12) & 1);
    r = expand_channel(r,dark);
    g = expand_channel(g,dark);
    b = expand_channel(b,dark);
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint16_t pal_read(uint32_t addr) { return s_palram[s_pal_bank][(addr >> 1) & 0xFFF]; }

void pal_write(uint32_t addr, uint16_t v) {
    uint32_t i = (addr >> 1) & 0xFFF;
    s_palram[s_pal_bank][i] = v;
    s_pens[s_pal_bank][i] = color_to_argb(v);
}

void pal_select_bank(int bank) { s_pal_bank = bank & 1; }

int pal_state_save(FILE *f) {
    int32_t misc[2];
    misc[0] = s_pal_bank | (s_shadow<<1);
    misc[1] = s_fix_use_bios;
    if (fwrite(s_palram, sizeof(s_palram), 1, f) != 1) return -1;
    return fwrite(misc, sizeof(misc), 1, f) == 1 ? 0 : -1;
}

int pal_state_load(FILE *f) {
    int32_t misc[2];
    if (fread(s_palram, sizeof(s_palram), 1, f) != 1) return -1;
    if (fread(misc, sizeof(misc), 1, f) != 1) return -1;
    for (int bank = 0; bank < 2; bank++)
        for (int i = 0; i < 0x1000; i++)
            s_pens[bank][i] = color_to_argb(s_palram[bank][i]);
    s_pal_bank = misc[0] & 1; s_shadow=(misc[0]>>1)&1;
    s_fix_use_bios = misc[1];
    return 0;
}

/* ---- loading ---- */

static void decode_sprites(const uint8_t *crom, size_t size) {
    size_t tiles = size / 128;
    s_spr = (uint8_t *)malloc(tiles * 256);
    for (size_t t = 0; t < tiles; t++) {
        const uint8_t *src = crom + t * 128;
        uint8_t *dst = s_spr + t * 256;
        for (int y = 0; y < 16; y++) {
            const uint8_t *l = src + 0x40 + y * 4, *r = src + y * 4;
            for (int x = 0; x < 8; x++) {
                dst[y * 16 + x] = (uint8_t)((((l[3] >> x) & 1) << 3) | (((l[1] >> x) & 1) << 2) |
                                            (((l[2] >> x) & 1) << 1) | ((l[0] >> x) & 1));
                dst[y * 16 + 8 + x] = (uint8_t)((((r[3] >> x) & 1) << 3) | (((r[1] >> x) & 1) << 2) |
                                                (((r[2] >> x) & 1) << 1) | ((r[0] >> x) & 1));
            }
        }
    }
    /* Tile numbers are masked to the next power of two, as the address
     * lines above the fitted ROMs are simply not connected. */
    uint32_t pow2 = 1;
    while (pow2 < tiles) pow2 <<= 1;
    s_spr_tiles_mask = pow2 - 1;
}

static uint8_t *decode_fix(const uint8_t *rom, size_t size) {
    /* 8x8, 32 bytes per tile; bytes $10/$18/$00/$08 hold column pairs
     * 0-1/2-3/4-5/6-7 for each row, left pixel in the low nibble. */
    static const int col_off[4] = {0x10, 0x18, 0x00, 0x08};
    size_t tiles = size / 32;
    uint8_t *out = (uint8_t *)malloc(tiles * 64);
    for (size_t t = 0; t < tiles; t++)
        for (int y = 0; y < 8; y++)
            for (int p = 0; p < 4; p++) {
                uint8_t b = rom[t * 32 + col_off[p] + y];
                out[t * 64 + y * 8 + p * 2] = b & 0x0F;
                out[t * 64 + y * 8 + p * 2 + 1] = b >> 4;
            }
    return out;
}

int video_load(const uint8_t *crom, size_t crom_size, const uint8_t *srom, size_t srom_size,
               const uint8_t *sfix, const uint8_t *zoom_rom) {
    decode_sprites(crom, crom_size);
    s_fix_cart = decode_fix(srom, srom_size);
    s_fix_cart_tiles = srom_size / 32;
    s_fix_bios = decode_fix(sfix, 0x20000);
    memcpy(s_zoom_rom, zoom_rom, sizeof(s_zoom_rom));
    for (int b = 0; b < 2; b++)
        for (int i = 0; i < 0x1000; i++) s_pens[b][i] = color_to_argb(0);
    return 0;
}

void video_set_fix_bios(int bios) { s_fix_use_bios = bios; }

void video_shutdown(void) {
    free(s_spr); free(s_fix_cart); free(s_fix_bios);
    s_spr = s_fix_cart = s_fix_bios = NULL;
}

/* ---- rendering ---- */

static int on_line(int scanline, int y, int rows) {
    if (rows > 0x20) rows = 0x20;
    int max_y = (y + rows * 16 - 1) & 0x1FF;
    if (max_y >= y) return scanline >= y && scanline <= max_y;
    return scanline >= y || scanline <= max_y;
}

int ng_screen_w = NG_SCREEN_W;

/* Screen column of hardware X `x`: the left margin shows the X values
 * just below 512 (sprite X wraps at 512). */
static int screen_x(int x) { return (x + (ng_screen_w - NG_SCREEN_W) / 2) & 0x1FF; }

/* Sprite copies the game asked for this frame (ng_game_t.extend), grouped
 * by the slot they copy: slot n's are s_extra[s_extra_at[n]..s_extra_at[n+1]). */
#define MAX_EXTRA 256
static int (*s_extend)(const uint16_t *, int, ng_extra_sprite_t *, int);
static ng_extra_sprite_t s_extra[MAX_EXTRA];
static int s_extra_at[382];

void video_set_extend(int (*fn)(const uint16_t *, int, ng_extra_sprite_t *, int)) { s_extend = fn; }

static void collect_extra(void) {
    ng_extra_sprite_t got[MAX_EXTRA];
    int n = s_extend ? s_extend(lspc_vram, ng_screen_w, got, MAX_EXTRA) : 0;
    if (n > MAX_EXTRA) n = MAX_EXTRA;
    int count[382] = {0};
    for (int i = 0; i < n; i++) if (got[i].slot < 381) count[got[i].slot + 1]++;
    s_extra_at[0] = 0;
    for (int k = 1; k < 382; k++) s_extra_at[k] = s_extra_at[k - 1] + count[k];
    int fill[381];
    memcpy(fill, s_extra_at, sizeof fill);
    for (int i = 0; i < n; i++) if (got[i].slot < 381) s_extra[fill[got[i].slot]++] = got[i];
}

#include "ms2.inc"
#include "planes.inc"
#include "actors.inc"

/* Exclude a stale tile only from the outer margins of a confirmed
 * scrolling layer. Never mask actors, chained sprites or the native image. */
static int ms2_stale_edge(int n,int sx,int rows){
    if(!ms2_p || ng_raw_wide || ng_screen_w<=320 || rows>32 ||
       (lspc_vram[0x8200+n]&64))return 0;
    int x=sx-(ng_screen_w-320)/2;
    if(x>=0 && x<=304)return 0;
    for(int k=0;k<3;k++){
        const MS2Plane *p=ms2_plane+k;
        if(!p->valid || (ms2_town && k==1))continue;
        int ring=p->ring;
        if(ms2_town && k==2 && n>=33 && n<65)ring=33;
        if(n<ring || n>=ring+32)continue;
        return !ext_aligned(n-ring,x,p->x-16*p->origin);
    }
    for(int k=0;k<4;k++){
        const EdgeMap *p=planes+k;
        int ring=p->m.ring;
        if(!ring || slot_for[ring]!=k+1 || p->live_ring || n<ring || n>=ring+32)continue;
        return !ext_aligned(n-ring,x,p->x);
    }
    return 0;
}

/* One line of sprite n, at screen column sx: its tiles, or a copy's art. */
static void draw_column(uint32_t *row, int n, int sx, int sprite_line, int rows, int zoom_y,
                        int zoom_x, const ng_extra_sprite_t *copy) {
    const uint32_t *pens = s_pens[s_pal_bank];
    const uint8_t *zx = s_zoom_x[zoom_x];
    int flip = copy ? copy->flip : 0, colour = copy ? copy->colour : 0;
    const uint8_t *gfx;
    const uint32_t *pal;
    uint16_t attr = 0;
    if (copy && copy->art) {
        gfx = copy->art + (sprite_line & 0x1FF) * 16;
        pal = pens + ((copy->pal & 0xFF) << 4);
    } else {
        int zoom_line = sprite_line & 0xFF;
        int invert = sprite_line & 0x100;
        if (invert) zoom_line ^= 0xFF;
        if (rows > 0x20) {
            /* Height 33+: the shrunk sprite repeats down the screen. */
            zoom_line %= (zoom_y + 1) << 1;
            if (zoom_line > zoom_y) {
                zoom_line = ((zoom_y + 1) << 1) - 1 - zoom_line;
                invert = !invert;
            }
        }
        int yt = s_zoom_rom[(zoom_y << 8) | zoom_line];
        int tile = yt >> 4, tile_row = yt & 0x0F;
        if (invert) { tile_row ^= 0x0F; tile ^= 0x1F; }

        uint32_t tm = (uint32_t)(n << 6) | (uint32_t)(tile << 1);
        attr = lspc_vram[tm + 1];
        uint32_t code = lspc_vram[tm] | (((uint32_t)attr << 12) & 0xF0000u);
        if (lspc_animation_enabled()) {
            if (attr & 8) code = (code & ~7u) | (lspc_anim_counter & 7);
            else if (attr & 4) code = (code & ~3u) | (lspc_anim_counter & 3);
        }
        if (attr & 0x0002) tile_row ^= 0x0F;
        gfx = s_spr + ((size_t)(code & s_spr_tiles_mask) << 8) + (tile_row << 4);
        pal = pens + ((attr >> 8) << 4);
    }
    if(!ms2_cart){
    /* Extend the cloud edges from their current sprite row. Keep the
     * source phase tied to the sprite as it scrolls past the camera. */
    if (!ng_raw_wide && !copy && ng_screen_w>320 && zoom_x==15 && zoom_y==255 &&
        ((n==33 && lspc_vram[n*64]==0xcef2) || (n==52 && lspc_vram[n*64]==0xcf3c)) &&
        (attr>>8)==0x24 && sx==(ng_screen_w-320)/2+(n==33?0:304)) {
        int left=n==33;
        int limit=(ng_screen_w-320)/2;
        /* Follow a shallow diagonal into the adjacent cloud columns.
         * The displacement grows from zero at the edge and is anchored
         * to sprite space, so motion cannot reset at tile boundaries. */
        for (int d=0;d<limit;d++) {
            int depth=d*3/4;
            int sy=sprite_line+(left?1:-1)*(d*d/112);
            if (sy<0 || sy>=rows*16) sy=sprite_line;
            int source=n+(left?1:-1)*(depth>>4);
            int index=64*source+2*(sy>>4);
            int flags=lspc_vram[index+1];
            int u=left?(depth&15):15-(depth&15);
            int v=sy&15;
            if(flags&1) u^=15;
            if(flags&2) v^=15;
            unsigned tile=lspc_vram[index]|((flags&0xf0)<<12);
            int ink=s_spr[((tile&s_spr_tiles_mask)<<8)+16*v+u];
            if(ink)row[left?sx-1-d:sx+16+d]=pens[(flags>>8)*16+ink];
        }
    }
    /* The last village house stops at native X=320. Continue each
     * intact storey at its own sprite priority and palette. The lower
     * strip is replaced independently as the hut breaks apart. */
    if (!ng_raw_wide && !copy && ng_screen_w>320 && sx>=(ng_screen_w+320)/2-16 &&
        sx+16<ng_screen_w && zoom_x==15 && zoom_y==255 && !(attr&255)) {
        unsigned tile=lspc_vram[n*64];
        int upper=tile==0xbbc8 && rows==4 && lspc_vram[n*64+6]==0xbbcb;
        int lower=tile==0xbbcd && rows==8 && lspc_vram[n*64+14]==0xbbd4;
        if (upper || lower) {
            for (int x=sx+16;x<ng_screen_w;x++) {
                int u=(x-sx-16)&31;
                unsigned base=u<16 ? (upper?0xbbab:0xbbd5) : tile;
                /* Continue the horizontal ridge without duplicating
                 * the diagonal support above the eaves. */
                if (upper && sprite_line<18) { base=tile; u=8+(u&7); }
                unsigned code=(base+(sprite_line>>4))&s_spr_tiles_mask;
                int ink=s_spr[(code<<8)+(sprite_line&15)*16+(u&15)];
                if (ink) row[x]=pal[ink];
            }
        }
    }
    /* The launch rocks at the left edge, then moves another 40 pixels
     * inboard at the landing. Anchor the extension to the last hull
     * column and preserve its transparent rail, palette and priority. */
    if(!copy && ng_screen_w>=360 && sx>0 && sx<=(ng_screen_w-320)/2+8 &&
       rows==6 && zoom_x==15 && zoom_y==255 && sprite_line<96 &&
       lspc_vram[n*64]==0xb908 && lspc_vram[n*64+10]==0xb90d &&
       !(attr & 0xff)){
        for(int d=1;d<=sx;d++){
            int u=(48-d)&15;
            unsigned code=(d<=16?0xb902:0xb908)+(sprite_line>>4);
            int ink=s_spr[((code & s_spr_tiles_mask)<<8)+(sprite_line&15)*16+u];
            if(ink)row[sx-d]=pal[ink];
        }
    }
    /* The launch wake starts ten pixels behind the stern. Continue
     * each phase from a matching crest in its own strip, preserving
     * transparent water, sprite priority and the live palette. */
    if (!ng_raw_wide && !copy && ng_screen_w > 320 && sx > 0 && sx <= (ng_screen_w-320)/2-2 &&
        rows == 1 && zoom_x == 15 && zoom_y == 255 && sprite_line < 16 &&
        (attr == 0x9500 || attr == 0xb500)) {
        unsigned base = lspc_vram[n*64];
        int span = 0;
        switch (base) {
            case 0xb915: span = 102; break;
            case 0xb91f: span = 122; break;
            case 0xb92a: span = 22; break;
            case 0xb935: span = 85; break;
        }
        if (span) {
            for (int x = 0; x < sx; x++) {
                int u = span - 1 - ((sx - 1 - x) % span);
                unsigned code = (base + (u >> 4)) & s_spr_tiles_mask;
                int ink = s_spr[(code << 8) + sprite_line*16 + (u & 15)];
                if (ink) row[x] = pal[ink];
            }
        }
    }

    }
    /* The first explosion cel can arrive in the extension with
     * the unused green palette. Do not cover the scene with its
     * uninitialized silhouette while the effect is off screen. */
    int flash=!ms2_cart && !copy && ng_screen_w>320 && sx>=(ng_screen_w+320)/2 &&
        sx<ng_screen_w && (lspc_vram[n*64]==0x2487 ||
        lspc_vram[n*64]==0x248a || lspc_vram[n*64]==0x2492);
    int stale=ms2_cart && !copy && zoom_x==15 && zoom_y==255 && ms2_stale_edge(n,sx,rows);
    int px = sx;
    for (int i = 0; i < 16; i++) {
        if (!zx[i]) continue;
        int c = ((attr ^ flip) & 1) ? gfx[15 - i] : gfx[i];
        if (c && colour) c = colour;
        if (c && px < ng_screen_w && !(stale && ext_margin(ext_view(ng_screen_w,320),px)) && !(flash && pal[c]==0xff00bd00u)) row[px] = pal[c];
        px = (px + 1) & 0x1FF;
    }
}

/* NGH-201's scroll manager maintains four layer records. Each describes a
 * column-major map, its own camera and a 32-column hardware sprite ring.
 * Read the map directly for tiles beyond the submitted hardware window.
 * The host-only columns never consume sprite slots or write to game RAM. */
#include <neogeorecomp/bus.h>
typedef struct {
    int sx, top, clip_left, finish, origin, metal, scene;
    uint16_t cells[16][2], next[16][2];
    uint8_t skip[16];
    int8_t join_dir[16];
    uint16_t anchor[16][2];
} margin_column;
typedef struct {
    int count, pass_y, custom, zone, origin, direction, truss_x, truss_y, hub_pal[3];
    margin_column col[10];
} margin_layer;
/* Inline map identity and world origin are supplied by the scroll manager.
 * The external strip contains palette indices, never a captured screen. */
static uint16_t wreck[48][136];
static int have_wreck;
static uint16_t pass[2][48][1360];
static uint16_t woods[2][48][264];
static int load_pass(void) {
    static int status;
    if (!status) {
        status=-1;
        FILE *f=fopen("../scenery/pass.bin","rb");
        if(!f) f=fopen("scenery/pass.bin","rb");
        if(f){
            if(fread(pass,1,sizeof pass,f)==sizeof pass && fread(woods,1,sizeof woods,f)==sizeof woods && fgetc(f)==EOF) status=1;
            fclose(f);
            f=fopen("../scenery/wreck.bin","rb");
            if(!f) f=fopen("scenery/wreck.bin","rb");
            if(f){
                have_wreck=fread(wreck,1,sizeof wreck,f)==sizeof wreck && fgetc(f)==EOF;
                fclose(f);
            }
        }
    }
    return status>0;
}
/* Five hand-composed edge strips, in map coordinates. Zero is
 * transparent, remaining entries use the current layer palette. */
static uint16_t zones[5][48][320];
static int zones_available(void){
    static int status;
    if (!status){
        status=-1;
        FILE *f=fopen("../scenery/zones.bin","rb");
        if(!f) f=fopen("scenery/zones.bin","rb");
        if(f){
            if(fread(zones,1,sizeof zones,f)==sizeof zones && fgetc(f)==EOF) status=1;
            fclose(f);
        }
    }
    return status>0;
}
static margin_layer margins[4];
static margin_layer *at_slot[381];
static unsigned char stale_slot[381];

static uint32_t map_long(uint32_t p) {
    return ((uint32_t)bus_peek16(p)<<16) | bus_peek16(p+2);
}
static int map_address(uint32_t p) {
    return !(p&1) && ((p>=0x100 && p<0x100000) || (p>=0x200000 && p<0x300000));
}

/* Column layout runs store the first world column, then height and
 * vertical offset. The game's pointer can be in the middle of a run. */
static int map_top(uint32_t p, int col) {
    if (!map_address(p)) return 0;
    for (int i=0;i<64;i++) {
        int start=bus_peek16(p), next=bus_peek16(p+4);
        if (start>col && start && p>=4) p-=4;
        else if (next<=col && next>start) p+=4;
        else return bus_peek16(p+2)&255;
    }
    return 0;
}

/* Some animated foreground strips are split from the map after
 * streaming. Infer their animation flags from the on-screen columns. */
static int animation_flags[512];
static void sample_animation(void) {
    static uint8_t hits[512];
    memset(hits,0,sizeof hits);
    memset(animation_flags,0,sizeof animation_flags);
    for (int n=1;n<381;n++) {
        int ctl=lspc_vram[0x8200+n], rows=ctl&63;
        if (!rows || (ctl&64) || (lspc_vram[0x8000+n]&0xfff)!=0xfff) continue;
        for (int j=0;j<rows && j<32;j++) {
            int attr=lspc_vram[n*64+2*j+1];
            if (!(attr&12)) continue;
            int y=(512-(ctl>>7)+16*j)&511;
            if (++hits[y]>=8) animation_flags[y]=attr&12;
        }
    }
}

/* A layer can be retargeted while the previous map still occupies
 * the whole screen. Negative columns then belong to the old ring.
 * Use the scroll manager's retained height and row offset. Never
 * reflect the incoming map into that part of the display. */
static int ring_byte(uint32_t p) {
    uint16_t word=bus_peek16(p&~1u);
    return (p&1) ? word&255 : word>>8;
}
static void retained_column(margin_layer *out, uint32_t r, int slot,
                            int index, int x, int cy) {
    int height=ring_byte(r+0x32+index)&63;
    if (!height || out->count>=10) return;
    int offset=bus_peek16(r+0x24)+ring_byte(r+0x52+index);
    margin_column *c=&out->col[out->count++];
    c->sx=x; c->top=cy;
    int first=(cy+NG_FIRST_VISIBLE)>>4;
    for (int t=0;t<16;t++) {
        int tile=(first+t+offset)&31;
        int addr=64*slot+2*tile;
        c->cells[t][0]=tile<height ? lspc_vram[addr] : 0;
        c->cells[t][1]=tile<height ? lspc_vram[addr+1] : 0;
    }
}

/* Snapshot the live scroll ring by world coordinate. A blank cell is
 * data, not permission to restore the undamaged ROM tile. Retain the
 * last submitted values for the narrow area that just left the ring. */
typedef struct { uint16_t tile,attr; } terrain;
typedef struct {
    int world, first, count, valid;
    terrain line[32];
} terrain_strip;
typedef struct {
    uint32_t map;
    int64_t clock;
    terrain_strip strip[64];
    /* Keep the donor selection stable through palette flashes. */
    struct {
        int edge,first,valid,choice[16];
        terrain key[18][16];
    } seam[2];
} terrain_view;
static terrain_view history[4];

static terrain lookup(const terrain_view *v,int x,int y) {
    const terrain_strip *s=&v->strip[x&63];
    if (!s->valid || s->world!=x || y<s->first || y>=s->first+s->count)
        return (terrain){0,0};
    return s->line[y&31];
}
static int captured(const terrain_view *v,int x,int y) {
    const terrain_strip *s=&v->strip[x&63];
    return s->valid && s->world==x && y>=s->first && y<s->first+s->count;
}
static void capture_ring(terrain_view *v,uint32_t r,uint32_t map,int base,int shift) {
    int start=(int16_t)bus_peek16(r+30), top=(int16_t)bus_peek16(r+32);
    int cols=bus_peek16(r+26), rows=bus_peek16(r+28);
    if (v->map!=map || ng_frame_start<=v->clock || ng_frame_start-v->clock>2*NG_CLOCKS_PER_FRAME)
        memset(v,0,sizeof *v);
    v->map=map; v->clock=ng_frame_start;
    if (cols>32 || rows>32) return;
    int delta=bus_peek16(r+36);
    for (int j=0;j<cols;j++) {
        int x=start+j, k=(x+shift)&31;
        terrain_strip *s=&v->strip[x&63];
        s->valid=1; s->world=x; s->first=top; s->count=rows;
        int height=ring_byte(r+50+k)&63, offset=delta+ring_byte(r+82+k);
        for(int y=top;y<top+rows;y++) {
            int n=(y+offset)&31, a=(base+k)*64+2*n;
            s->line[y&31]=n<height?(terrain){lspc_vram[a],lspc_vram[a+1]}:(terrain){0,0};
        }
    }
}

/* Match a strip in the same scrolling layer. Compare actual palette
 * colours and transparency at the join. Keep the source in its original
 * orientation and favour one continuous run across neighbouring rows. */
static uint32_t sample_tile(terrain a,int x,int y) {
    if (!(a.tile|a.attr)) return 0;
    unsigned code=a.tile|((a.attr<<12)&0xf0000u);
    int col=x^((a.attr&1)?15:0), row=y^((a.attr&2)?15:0);
    int pen=s_spr[((size_t)(code&s_spr_tiles_mask)<<8)+row*16+col];
    return pen?s_pens[s_pal_bank][(a.attr>>8)*16+pen]:0;
}
static int difference(uint32_t a,uint32_t b) {
    if (a==b) return 0;
    if (!a || !b) return 640;
    return abs((int)(a&255)-(int)(b&255))+
        abs((int)((a>>8)&255)-(int)((b>>8)&255))+
        abs((int)((a>>16)&255)-(int)((b>>16)&255));
}
static void match_strips(terrain_view *v,int edge,int dir,int first,int *choice) {
    enum { MIN_SHIFT=48, N=177 };
    int side=dir>0;
    int same=v->seam[side].valid && edge==v->seam[side].edge && first==v->seam[side].first;
    for (int k=0;k<18;k++) for(int t=0;t<16;t++) {
        terrain a=lookup(v,edge-k*dir,first+t);
        terrain *prev=&v->seam[side].key[k][t];
        if (a.tile!=prev->tile || a.attr!=prev->attr) same=0;
        *prev=a;
    }
    if(same) {
        memcpy(choice,v->seam[side].choice,sizeof v->seam[side].choice);
        return;
    }
    v->seam[side].edge=edge;
    v->seam[side].first=first;
    v->seam[side].valid=1;
    int score[N]={0}, path[16][N], best=0;
    for(int t=0;t<16;t++) {
        int y=first+t, next[N], last=best;
        terrain a=lookup(v,edge,y);
        uint32_t samples[8][MIN_SHIFT+N+3];
        int x=dir>0?15:0;
        for(int j=0;j<8;j++) for(int z=0;z<MIN_SHIFT+N+3;z++) {
            terrain b=lookup(v,edge-dir*(z>>4),y);
            samples[j][z]=sample_tile(b,x^(z&15),j*2);
        }
        for(int k=0;k<N;k++) {
            int distance=k+MIN_SHIFT, cost=k*3;
            for(int j=0;j<16;j+=2) {
                uint32_t p=sample_tile(a,x,j);
                for(int q=-3;q<40;q+=(q<1?1:7)) {
                    int z=distance-1-q;
                    uint32_t other=samples[j>>1][z];
                    if (q==0) cost+=2*difference(p,other);
                    else if(q<0) cost+=difference(samples[j>>1][-q-1],other);
                    else if(!!other!=!!p) cost+=280;
                }
            }
            int stay=score[k]<=score[last]+14000;
            path[t][k]=stay?k:last;
            next[k]=score[path[t][k]]+cost;
            if (!k || next[k]<next[best]) best=k;
        }
        memcpy(score,next,sizeof score);
    }
    for(int t=15;t>=0;t--) {
        choice[t]=best+MIN_SHIFT;
        best=path[t][best];
    }
    memcpy(v->seam[side].choice,choice,sizeof v->seam[side].choice);
}
static int empty_tile(terrain a) {
    static const uint8_t zero[256]={0};
    unsigned code=a.tile|((a.attr<<12)&0xf0000u);
    return !(a.tile|a.attr) || !memcmp(zero,s_spr+((size_t)(code&s_spr_tiles_mask)<<8),256);
}

/* A map can be rounded up to a tile boundary with partially used
 * columns. Only extend rows that are empty across the entire visible extension.
 * Never classify a destruction write as original padding. */
static unsigned padded_rows(const terrain_view *v,uint32_t data,int w,int h,
                            int edge,int dir,int first) {
    int count=dir>0?w-1-edge:edge;
    if (count<1 || count>8) return 0;
    /* Some maps pack unrelated artwork past a four-column gutter.
     * Bound the search to the wider field and one guard column. */
    if (count>4) count=4;
    unsigned mask=0;
    for(int t=0;t<16;t++) {
        int y=first+t;
        if(y<0 || y>=h || empty_tile(lookup(v,edge,y))) continue;
        int k;
        for(k=1;k<=count;k++) {
            int col=edge+k*dir;
            uint32_t p=data+4u*(col*h+y);
            if(!map_address(p) || !empty_tile((terrain){bus_peek16(p),bus_peek16(p+2)})) break;
            if (captured(v,col,y) && !empty_tile(lookup(v,col,y))) break;
        }
        if(k>count) mask|=1u<<t;
    }
    return mask;
}
static void put_cell(margin_column *c,int t,terrain a) {
    c->cells[t][0]=a.tile;
    c->cells[t][1]=a.attr;
}

/* Match a pixel-aligned strip without reversing the artwork. Preserve
 * the original palette, animation bits and flips of both source tiles. */
static void continue_row(margin_column *c,int t,const terrain_view *v,int world,
                         int dir,int distance,int y,int first_join) {
    /* An exact map or history column always has priority. Only join
     * the first synthetic column to its live neighbour. */
    terrain edge=lookup(v,world-dir,y);
    if(first_join && (edge.tile || edge.attr)){
        c->join_dir[t]=dir;
        c->anchor[t][0]=edge.tile;
        c->anchor[t][1]=edge.attr;
    }
    int sx=world*16-dir*distance;
    put_cell(c,t,lookup(v,sx>>4,y));
    c->skip[t]=sx&15;
    c->next[t][0]=c->next[t][1]=0;
    if (sx&15) {
        terrain a=lookup(v,(sx>>4)+1,y);
        c->next[t][0]=a.tile; c->next[t][1]=a.attr;
    }
}


/* A streamed foreground actor can span the gap between the right
 * margin and X=512. Its trailing columns then alias the left edge.
 * Match live unscaled strips to the actor's signed position before
 * accepting the hardware's nine-bit X. */
static struct { int tile, rows, x; } wrapped[64];
static int wrapped_count,signal_x,carrier;
static void collect_wrapped_scenery(void) {
    for (unsigned a=0x1008a0; a<0x106e00; a+=0xa0) {
        unsigned handler=map_long(a);
        if (handler==0x7311a && (int16_t)bus_peek16(a+34)>340)
            carrier=1;
        if (handler==0x53a18 && (int16_t)bus_peek16(a+34)>400)
            signal_x=(int16_t)bus_peek16(a+34);
        if (handler!=0x4d72e) continue;
        int anchor=(int16_t)bus_peek16(a+0x22);
        if (anchor<200) continue;
        unsigned anim=map_long(a+0x40);
        if (anim<0x200000 || anim>0x2ffff8) continue;
        unsigned p=map_long(anim+2);
        if (p<0x200000 || p>0x2ffff0) continue;
        int groups=bus_peek16(p)>>8;
        if (groups>32 || (bus_peek16(p)&255)) continue;
        p+=2;
        for (int j=0;j<groups && p<0x2ffff8;j++) {
            int left=anchor+(int16_t)bus_peek16(p);
            int size=bus_peek16(p+4),cols=size>>8,rows=size&255;
            if (!rows || rows>32 || !cols || cols>32) break;
            p+=6;
            if (p+2*cols*rows>0x300000) break;
            for (int c=0;c<cols;c++,p+=2*rows) {
                int x=left+16*c;
                if (x<512-(ng_screen_w-320)/2-32) continue;
                if (wrapped_count==64) return;
                wrapped[wrapped_count].tile=bus_peek16(p);
                wrapped[wrapped_count].rows=rows;
                wrapped[wrapped_count++].x=x;
            }
        }
    }
}

/* VRAM slots may change between line zero and the visible strip. */
static int wrapped_strip(int n, int x, int rows) {
    /* The signal swaps frames before the previous frame has
     * cleared VRAM. Check the entire signal tile family. */
    /* The carrier spans both sides of the sprite coordinate wrap.
     * Only discard its far-right components, never the leading end. */
    if (carrier && (x>=448 || x<96)) {
        int bank=lspc_vram[n*64+1]>>8;
        int t=lspc_vram[n*64];
        if ((bank==0x96 && t>=0x7400 && t<0x7700) ||
            ((bank==0xc2 || bank==0xa6) && t>=0x9100 && t<0x9400) ||
            (bank==0xa8 && t>=0xe500 && t<0xe700)) return 1;
    }
    if (signal_x && (x<64 || x>432)) {
        unsigned t=lspc_vram[n*64];
        if (!t && rows>1) t=lspc_vram[n*64+2];
        if (t>=0xa650 && t<=0xa6ef && abs(x+(x<64?512:0)-signal_x)<=64) return 1;
    }
    if (!wrapped_count || (x>160 && x<416)) return 0;
    for (int i=0;i<wrapped_count;i++) {
        if (wrapped[i].tile!=lspc_vram[n*64] || wrapped[i].rows!=rows) continue;
        int dx=((x-wrapped[i].x+768)&511)-256;
        if (dx>=-16 && dx<=16) return 1;
    }
    return 0;
}

static void prepare_margins(void) {
    static const uint32_t records[]={0x106f6c,0x107fe8,0x108064,0x1080e0};
    int margin=(ng_screen_w-320)/2;
    memset(at_slot,0,sizeof at_slot);
    carrier=signal_x=0; wrapped_count=0; memset(stale_slot,0,sizeof stale_slot);
    if (margin<=0 || margin>80) return;
    collect_wrapped_scenery();
    sample_animation();
    for (int i=0;i<4;i++) {
        uint32_t r=records[i], map=map_long(r+14);
        if (!(bus_peek16(r+12)&0x100) || !map_address(map)) continue;
        int base=1+bus_peek16(r+40), w=bus_peek16(map), h=bus_peek16(map+2);
        uint32_t data=map_long(map+4), runs=map_long(r+18);
        if (base>349 || !w || !h || w>4096 || h>1024 || !map_address(data)) continue;
        int cx=(int16_t)bus_peek16(r+4), cy=(int16_t)bus_peek16(r+8);
        int shift=bus_peek16(r+34), left=cx>>4;
        /* On a busy frame the scheduled camera can lead the hardware.
         * Anchor the seams to a submitted column, including wrapped X. */
        for (int k=9;k<=19;k++) {
            int slot=base+((left+shift+k)&31);
            uint16_t ctl=lspc_vram[0x8200+slot];
            if (!(ctl&63) || (ctl&64)) continue;
            int shown=lspc_vram[0x8400+slot]>>7;
            int dx=(left+k)*16-shown-cx;
            if (dx < -15 || dx > 15) continue;
            cx+=dx;
            int dy=(((ctl>>7)-cy+8)&15)-8;
            if (dy>=-5 && dy<=5) cy+=dy;
            left=cx>>4;
            break;
        }
        margin_layer *out=&margins[i];
        memset(out,0,sizeof *out);
        at_slot[base]=out;
        terrain_view *v=&history[i];
        capture_ring(v,r,map,base,shift);
        int shown_cols=0;
        for (int n=base;n<base+32;n++)
            if ((lspc_vram[0x8200+n]&63) && !(lspc_vram[0x8200+n]&64)) shown_cols++;
        /* A layer can be hidden for a cut or an explosion without
         * clearing its map record. Its margins must disappear too. */
        if (!shown_cols) continue;
        /* The boat stops 32 pixels short of the torn girder. Carry
         * the top flange into the break only while its supports exist.
         * The opening underneath and the moving wreck stay live. */
        if(map==0x9396a && w==72 && h==18 && cx+320+margin>704 && cx<=384 &&
           !empty_tile(lookup(v,41,5)) && !empty_tile(lookup(v,41,8)) &&
           !empty_tile(lookup(v,42,5)) && !empty_tile(lookup(v,43,5))){
            out->truss_x=704-cx+margin;
            out->truss_y=80-cy;
        }
        /* The cloud curtain is updated during scanout. Its controller
         * can lead the live tiles by a full vertical scroll step. */
        if (map==0x938f2 && w==20 && h==16) continue;
        int zone=0, origin=0, dir=-1;
        if (map==0x91940 && w==120 && h==18 && cx>=0 && cx<margin) zone=1;
        if (map==0x9373a && w==123 && h==16 && cx>=0 && cx<margin) zone=2;
        if (map==0x92f16 && w==158 && h==19){
            if(cx<=2208 && cx+margin>2208){zone=3;origin=2528;dir=1;}
            /* The original facade occupies column 51. Require the live
             * empty upper wall and the exposed lower ruins together. */
            if(cx>=816 && cx-margin<816 && captured(v,51,4) &&
               empty_tile(lookup(v,51,4)) && !empty_tile(lookup(v,51,9))){
                zone=5;origin=816;
            }
        }
        if(map==0x93ae6 && w==83 && h==26 && cx<=1008 && cx+margin>1008){
            zone=4; origin=1328; dir=1;
        }
        if(zone && margin<=48 && zones_available()){
            out->zone=zone;out->direction=dir;out->origin=origin-cx+margin;
            /* Both jungle entry rings have an eight-line offset relative
             * to their map records. Match the actual submitted tile phase. */
            out->pass_y=cy+(zone==1?-8:zone==2?8:0);
        }
        if (map==0x92dc4 && w==20 && h==51 && cx==0 && margin<=48 && load_pass()) {
            out->custom=2; out->pass_y=cy;
            continue;
        }
        if (map==0x92d94 && w==32 && h==85 && cx==64 && margin<=48 && load_pass()) {
            out->custom=1;
            /* The mountain battery swaps its flat back plate for a
             * brown hub. Inspect the live pen, independent of fades. */
            if(have_wreck && captured(v,23,42)){
                terrain a=lookup(v,23,42);
                unsigned code=a.tile|((a.attr<<12)&0xf0000u);
                int u=(a.attr&1)?0:15, t=(a.attr&2)?11:4;
                unsigned ink=s_spr[((size_t)(code&s_spr_tiles_mask)<<8)+16*t+u];
                if((a.attr>>8)==0x4e && ink>0 && ink<9)out->custom=3;
            }
            /* The three live hub tiles cover that plate for two more
             * frames during destruction. Follow their palette banks,
             * including hit flashes, without assuming a sprite slot. */
            if(cy+NG_FIRST_VISIBLE<688 && cy+NG_FIRST_VISIBLE+224>651){
                for(int n=1;n<381;n++){
                    int addr=n*64;
                    unsigned tile=lspc_vram[addr];
                    if(tile!=0xbfe9 && tile!=0xbff8 && tile!=0xc006 && tile!=0xbfd1)continue;
                    if(lspc_vram[addr+2]!=tile+1 || lspc_vram[addr+4]!=tile+2 ||
                       (lspc_vram[0x8200+n]&63)!=3 ||
                       (lspc_vram[0x8400+n]>>7)!=304)continue;
                    for(int j=0;j<3;j++)out->hub_pal[j]=1+(lspc_vram[addr+2*j+1]>>8);
                    break;
                }
            }
            out->pass_y=cy;
            continue;
        }
        int first=(cy+NG_FIRST_VISIBLE)>>4;
        /* The lower lip changes from open water to a seven-tile
         * waterfall. One frame can still have the old four-row height.
         * Submit the incoming lip at the same horizontal phase. */
        int lip=(map==0x91d3c && w==28 && h==24 && cx>=128-margin && cx<=143);
        int handoff=(map==0x91ddc && w==26 && h==7 && cx>=-320 && cx<-304);
        if(lip || handoff){
            int x0=(lip?448:0)-cx+margin;
            unsigned next=map_long(0x91ddc + 4);
            int top=lip?cy-192:cy;
            for(int k=0;k<4 && x0+16*k<ng_screen_w;k++){
                int x=x0+16*k;
                int slot=base+(((lip?28:0)+k+shift)&31);
                if(!map_address(next) || (handoff && (k || (lspc_vram[0x8200+slot]&63)!=4)))continue;
                margin_column *c=&out->col[out->count++];
                c->sx=x;c->top=top;
                /* Only the stale four-row slot can expose a sliver
                 * inside the original view. Limit repair to four pixels. */
                int pending=(lspc_vram[0x8200+slot]&63)==4;
                c->clip_left=margin+320-(pending?4:0);
                for(int t=0;t<16;t++){
                    int y=((top+NG_FIRST_VISIBLE)>>4)+t;
                    if(y<0||y>=7)continue;
                    unsigned p=next+4u*(k*7+y);
                    put_cell(c,t,(terrain){bus_peek16(p),bus_peek16(p+2)});
                }
            }
        }
        /* If the seam tile straddles the viewport, the hardware is
         * still showing the old transparent tile. Clip its replacement
         * to the exposed part of the margin. */
        if(map==0x919de && cx>1200 && cx<1216 && map_long(records[3]+14)==0x91c3e){
            unsigned next=map_long(0x91e0e + 4);
            if(map_address(next)){
                margin_column *c=&out->col[out->count++];
                c->sx=1520-cx+margin;c->top=cy;c->clip_left=margin+320;
                for(int t=0;t<16;t++){
                    int y=first+t+1;
                    if(y>=0 && y<12)
                        put_cell(c,t,(terrain){bus_peek16(next+4*y),bus_peek16(next+4*y+2)});
                }
            }
        }
        int bounded=left>=0 && left<w && w>=20 && cx+320<=w*16+15;
        int loop=left>=0 && left+19>=w && !bounded && w>=16;
        /* Some long parallax layers wrap a shorter tile map. Only use
         * modulo indexing if the submitted tiles confirm the period. */
        if (loop) {
            int matches=0, tested=0;
            for(int j=0;j<20;j+=3) for(int t=0;t<15;t+=2) {
                int y=first+t, world=left+j;
                if (y<0 || y>=h) continue;
                terrain a=lookup(v,world,y);
                if (!(a.tile|a.attr)) continue;
                uint32_t p=data+4u*((world%w)*h+y);
                if (!map_address(p)) continue;
                matches+=a.tile==bus_peek16(p); tested++;
            }
            loop=matches>=4 && matches*4>=tested*3;
        }
        for (int side=0;side<2;side++) {
            int dir=side?1:-1;
            int edge=left+(side ? 19+((cx&15)!=0) : 0);
            unsigned pad=bounded && edge<w?padded_rows(v,data,w,h,edge,dir,first):0;
            int choice[16], matched=0;
            int start_j=side && (!(cx&15) || (bounded && edge>=w))?0:1;
            for (int j=start_j;j<=5 && out->count<10;j++) {
                int world=left+(side ? 20+j : -j);
                int x=16*world-cx+margin;
                if (x>=ng_screen_w || x+16<=0) break;
                int slot=base+((world+shift)&31);
                if(lip && world>=28)continue;
                if(out->zone && dir==out->direction &&
                   (dir>0 ? x>=out->origin : x+16<=out->origin)){
                    if ((lspc_vram[0x8400+slot]>>7)==((x-margin)&511)) stale_slot[slot]=1;
                    continue;
                }
                int located=(lspc_vram[0x8400+slot]>>7)==((x-margin)&511);
                int submitted=located && (lspc_vram[0x8200+slot]&63);
                /* Camera shake can cross zero repeatedly. Keep the
                 * outgoing ring on both sides of zero, even after a
                 * new foreground has replaced the visible map. */
                if(world<0 && (map==0x91d3c || map==0x91d98 || map==0x91ddc || map==0x91e0e || map==0x92f16)){
                    if(!submitted) retained_column(out,r,slot,slot-base,x,cy);
                    continue;
                }
                /* Keep the previous town columns until they actually
                 * leave the wide view. The camera origin crosses zero
                 * before the remaining rooftops have scrolled out. */
                if(world<0 && map==0x9230c && w==24 && h==24 && cx>=0 && cx<margin){
                    if(!submitted) retained_column(out,r,slot,slot-base,x,cy);
                    continue;
                }
                /* The incoming cliff first appears in the old ring's
                 * last column. Draw the next columns one row lower in
                 * map coordinates, matching the incoming vertical origin. */
                if(map==0x919de && w==96 && h==18 && world>=95 && x>=margin+320 &&
                   map_long(records[3]+14)==0x91c3e && !submitted){
                    unsigned next=map_long(0x91e0e + 4);
                    if(map_address(next) && bus_peek16(0x91e0e)==16 && bus_peek16(0x91e10)==12){
                        margin_column *c=&out->col[out->count++];
                        c->sx=x;c->top=cy;
                        for(int t=0;t<16;t++){
                            int y=first+t+1;
                            if(y<0||y>=12)continue;
                            unsigned p=next+4u*((world-95)*12+y);
                            put_cell(c,t,(terrain){bus_peek16(p),bus_peek16(p+2)});
                        }
                        continue;
                    }
                }
                /* The waterfall ring switches to a single row of foam
                 * beyond the cliff. Do not loop the shipwreck there. */
                if(map==0x91c3e && world>=w && w==18 && h==19){
                    if(!submitted) retained_column(out,r,slot,slot-base,x,cy);
                    continue;
                }
                /* During village handover a four-tile water slot can
                 * carry the new hut tiles before its height is committed. */
                if(map==0x91b82 && world>=0 && world<w && x>=margin+320 &&
                   submitted && (lspc_vram[0x8200+slot]&63)==4 && (ring_byte(r+50+slot-base)&63)==11){
                    stale_slot[slot]=1;
                    margin_column *c=&out->col[out->count++];
                    c->sx=x;c->top=cy;
                    for(int t=0;t<16;t++){
                        int y=first+t;
                        if(y>=0 && y<h) put_cell(c,t,lookup(v,world,y));
                    }
                    continue;
                }
                if (world<0 && cx<0) {
                    if (submitted) continue;
                    int first_streamed=(cx+(int16_t)bus_peek16(r+0x16))>>4;
                    if (!side || world<first_streamed+bus_peek16(r+0x1a))
                        retained_column(out,r,slot,slot-base,x,cy);
                    continue;
                }
                /* Second river truss. Finish the flange and underside
                 * only where the outermost live girder is still present. */
                if(map==0x9396a && w==72 && h==18 && world==68 && x>=margin+320 && cx<=736 && out->count<9 &&
                   lookup(v,66,5).tile==0xc8c7 && lookup(v,66,6).tile==0xc8cb){
                    margin_column *c=&out->col[out->count++];
                    c->sx=x;c->top=cy;
                    for(int t=0;t<16;t++){
                        int y=first+t;
                        if(y<5 || y>7)continue;
                        unsigned p=data+4u*(67*h+y);
                        put_cell(c,t,(terrain){bus_peek16(p),bus_peek16(p+2)});
                    }
                }
                int col=loop?((world%w)+w)%w:world;
                /* Airfield sky. The final cloud bank continues the
                 * pattern from columns 17..19 at 29..31. Follow the
                 * matching live columns past the map's right end.
                 * Keep the sky's own scroll phase, even during shake. */
                if (map==0x93b86 && w==32 && h==7 && world>=32 && world<=34 &&
                    cx>=0 && cx+320<=512 && !submitted) {
                    margin_column *c=&out->col[out->count++];
                    c->sx=x; c->top=cy;
                    for(int t=0;t<16;t++){
                        int y=first+t;
                        if(y>=0 && y<h) put_cell(c,t,lookup(v,world-12,y));
                    }
                    continue;
                }
                int missing=col<0 || col>=w;
                if (pad && !matched) {
                    match_strips(v,edge,dir,first,choice);
                    matched=1;
                }
                /* The ascending railway repeats every four columns,
                 * one row higher. Continue the actual sleeper phase
                 * through the left edge, including transparent gaps. */
                if(map==0x9237c && w==64 && h==35 && world<0 && world>=-4 && cx>=0 && cy<224){
                    if(submitted)stale_slot[slot]=1;
                    margin_column *c=&out->col[out->count++];
                    c->sx=x;c->top=cy;
                    for(int t=0;t<16;t++)
                        put_cell(c,t,lookup(v,world+4,first+t-1));
                    continue;
                }
                if (missing) {
                    if (submitted) stale_slot[slot]=1;
                    if (!matched) {
                        match_strips(v,world-dir,dir,first,choice);
                        matched=1;
                    }
                    margin_column *c=&out->col[out->count++];
                    c->sx=x; c->top=cy;
                    if(!side && world<0 && cx>=0 &&
                       (map==0x934b6 || map==0x921f2 || map==0x92728)){
                        c->scene=i+1;
                        c->origin=margin-cx;
                    }
                    if(side && map==0x91d98 && w==24 && h==18 && cx>=24 && cx<=79) {
                        c->finish=lookup(v,23,8).tile==0x6957?2:1;
                        c->origin=392-cx+margin;
                        c->metal=lookup(v,23,9).attr>>8;
                    }
                    if(side && map==0x934b6 && w==270 && h==16 && cx<=4000) {
                        c->finish=3;
                        c->origin=4320-cx+margin;
                    }
                    for(int t=0;t<16;t++){
                        int y=first+t;
                        /* Both river surfaces repeat on an eight-tile boundary.
                         * Keep their live animation flags, including the foam. */
                        if(!side && world<0 && cx>=0 && (map==0x939ae ||
                           (map==0x9396a && (y==12 || y==13)))){
                            put_cell(c,t,lookup(v,world+8,y));
                            continue;
                        }
                        int distance=choice[t];
                        if(!side && world<0 && cx>=0){
                            /* Fixed source offsets by absolute map row. Moving
                             * the camera or fading the palette cannot change
                             * the layout. continue_row still reads live tiles. */
                            static const uint16_t ruins[18]={
                                136,136,136,320,320,320,320,320,320,
                                141,166,129,123,182,64,83,83,83};
                            if(map==0x92728 && y>=0 && y<18)distance=ruins[y];
                            if(map==0x9275a || map==0x934b6 || map==0x921f2)distance=48;
                        }
                        int join=(pad&(1u<<t)) ? world==edge+dir : (world==-1 || world==w);
                        continue_row(c,t,v,world,dir,distance,y,join);
                    }
                    continue;
                }
                if (submitted && !pad) continue;
                margin_column *c=&out->col[out->count++];
                c->sx=x; c->top=cy;
                int start=map_top(runs,col);
                for (int t=0;t<16;t++) {
                    int y=first+t;
                    if (pad&(1u<<t)) {
                        continue_row(c,t,v,world,dir,choice[t],y,world==edge+dir);
                        continue;
                    }
                    if (submitted) {
                        put_cell(c,t,(terrain){0,0});
                        continue;
                    }
                    if (captured(v,world,y)) {
                        put_cell(c,t,lookup(v,world,y));
                        continue;
                    }
                    put_cell(c,t,(terrain){0,0});
                    if (y<start || y>=h) continue;
                    uint32_t p=data+4u*(col*h+y);
                    if (!map_address(p)) continue;
                    c->cells[t][0]=bus_peek16(p);
                    c->cells[t][1]=bus_peek16(p+2);
                    int flags=animation_flags[(16*y-cy)&511];
                    /* Another layer on the same scanline may animate.
                     * Keep transparent map padding on its original tile. */
                    if (flags && !(c->cells[t][1]&12) && !(c->cells[t][0]&7) &&
                        !empty_tile((terrain){c->cells[t][0],c->cells[t][1]}))
                        c->cells[t][1]|=flags;
                }
            }
        }
    }
}


/* Reconstruct the join in layer coordinates, before sprite compositing.
 * Use the live animation phase and choose only existing palette colours.
 * A transparent sample ends the run, preserving holes and silhouettes. */
static uint32_t join_pixel(const uint16_t *cell,int x,int y) {
    unsigned a=cell[1], code=cell[0]|((a<<12)&0xf0000u);
    if(!a && !code) return 0;
    if (lspc_animation_enabled()) {
        if (a & 8) code=(code&~7u)|(lspc_anim_counter&7);
        else if (a & 4) code=(code&~3u)|(lspc_anim_counter&3);
    }
    unsigned off=(((y&15)^((a&2)?15:0))*16)+(x^((a&1)?15:0));
    unsigned pen=s_spr[((size_t)(code&s_spr_tiles_mask)<<8)+off];
    return pen?s_pens[s_pal_bank][(a>>8)*16+pen]:0;
}
static int colour_cost(uint32_t a,uint32_t b){
    int r=(int)(a&255)-(int)(b&255);
    int g=(int)((a>>8)&255)-(int)((b>>8)&255);
    int l=(int)((a>>16)&255)-(int)((b>>16)&255);
    return r*r+g*g+l*l;
}
static void join_strip(uint32_t *row,const margin_column *c,int t,int y){
    static const int weights[]={41,31,20,12,6};
    int dir=c->join_dir[t],start=dir>0?0:15;
    uint32_t prev=join_pixel(c->anchor[t],15-start,y);
    if(!prev)return;
    int margin=(ng_screen_w-320)/2;
    for(int d=0;d<5;d++){
        int x=c->sx+start+dir*d;
        if(x<0 || x>=ng_screen_w || (x>=margin && x<margin+320)) break;
        int u=start+dir*d+c->skip[t],v=u+dir;
        const uint16_t *cell=u<16?c->cells[t]:c->next[t];
        uint32_t cur=join_pixel(cell,u&15,y);
        uint32_t next=join_pixel(v<16?c->cells[t]:c->next[t],v&15,y);
        if(!cur || !next) break;
        int w=weights[d];
        if(colour_cost(prev,cur)<400)w/=2;
        uint32_t best=cur;
        int score=w*colour_cost(cur,prev)+10*colour_cost(cur,next);
        if(score){
            const uint32_t *pal=s_pens[s_pal_bank]+(cell[1]>>8)*16;
            for(int k=0;k<16;k++){
                uint32_t p=k?pal[k]:prev;
                int cost=w*colour_cost(p,prev)+(90-w)*colour_cost(p,cur)+10*colour_cost(p,next);
                if(cost<score){best=p;score=cost;}
            }
        }
        row[x]=prev=best;
    }
}
/* Details at solid map ends. Coordinates belong to the map, not the
 * window. Index zero leaves the reconstructed surface visible. */
static int boss_casting(int x,int y,int broken) {
    static const unsigned char pipe[]={6,4,2,1,2,3,4,4,5,6,6};
    static const unsigned char brass[]={12,10,8,7,8,9,9,10,12};
    static const unsigned char band[]={6,1,3,4,5,6};
    static const unsigned char stud[5][5]={
        {0,6,6,6,0},{6,1,11,3,6},{6,2,3,4,6},{6,4,5,5,6},{0,6,6,6,0}};
    if(y<0 || y>206 || x<0 || x>=48)return 0;
    unsigned noise=(x*179u+y*263u+x*y*71u)%103;
    /* A bent oil line and two brass couplings disappear behind the
     * upper lip. The rupture follows the live wreck tile change. */
    int bend=y<41?12:(y<65?(65-y)/2:0);
    int u=x-5-bend;
    int rim=133-x/5;
    if(y<rim){
        int k=y<55?y-26:y-90;
        if(broken && y>36+x/4 && y<49+x/4 && u>=-2 && u<=12){
            if(y==48+x/4)return 2;
            if(y==47+x/4)return 5;
            return 0;
        }
        if(u>=-2 && u<=12 && k>=0 && k<8){
            if(k==0 || k==7)return 6;
            if(k==1)return u<6?7:9;
            if(k==6)return 10;
            return brass[(u+2)*8/14];
        }
        if(u>=0 && u<=10){
            if(y>=99 && (y%6)<2)return y%6?5:6;
            if(noise<4 && u>2 && u<8)return 5;
            if(u==3 && y%31<11 && y%7!=0)return 11;
            if(u==2 && noise<24)return 4;
            return pipe[u];
        }
        if(y>110 && y<126 && u>=-3 && u<=13) {
            int w=y-111;
            if(w<3 || w>11)return w%2?8:10;
            if(u==-3||u==13)return 6;
        }
        int v=x-25-(y<95?(95-y)/9:0);
        if(y>53 && v>=0 && v<9)return brass[v];
        return 0;
    }
    /* Curved gunmetal cheek, rolled lower flange and a slanted
     * reinforcement. Keep the rubble and spray below it untouched. */
    int z=y-rim;
    /* Small cast irregularities and a double row of highlights. */
    if(x<3 && z>1 && y<196)return 0;
    int bottom=203-x/4;
    if(y>=bottom+4)return 0;
    if(y>=bottom-1)return (int[]){6,15,10,6,6}[y-bottom+1];
    if(y>=bottom-6)return (int[]){6,2,3,4,5}[y-bottom+6];
    if(z<6){
        if(z==1 && ((x+4)%11<4 || noise<36))return 11;
        if(z==2 && noise<38)return 2;
        return band[z];
    }
    int rib=x-9-(z-6)/5;
    if (rib>=-4 && rib<=11 && (z==7||y==bottom-9))return 6;
    if (rib>=-4 && rib<=11 && (z==8||y==bottom-8))return rib>6?4:1;
    if(rib>=-2 && rib<=9){
        if(rib>=1 && rib<6 && ((z>=9 && z<14)||(y>=bottom-15 && y<bottom-10)))
            { int p=stud[(z<14?z-9:y-bottom+15)][rib-1];return p?p:4; }
        if(rib==-1 && noise<55)return noise<21?11:1;
        if(rib==0 && noise<57)return 1;
        if(rib>1 && rib<6 && z%11==2)return 5;
        return (int[]){6,3,2,3,4,4,4,5,5,6,6,5}[rib+2];
    }
    if(x<4)return 0;
    if (rib<-2) {
        if(x<6+(z/10))return 0;
        if(z>15 && (z%15)<4)return (int[]){5,6,3,2}[z%15];
        if(z%15==4 && noise<55)return 1;
    }
    if(z>8 && z<15 && (x+z)%13<3)return noise>47?3:1;
    if(y>bottom-13 && y<bottom-9 && x%13>=4 && x%13<9) {
        int p=stud[y-bottom+14][x%13-4]; if(p)return p;
    }
    int shade=z<11?2:z<19?3:z<32?4:5;
    if(x>25 && z>=19 && z<41 && (z-19)%7<5){
        int q=(z-19)%7;
        if(x>28+abs(q-2))return (int[]){5,6,6,5,3}[q];
    }
    if(broken && x>20 && z>6 && z<40){
        int scar=x+z/2+((z/6)&1)*2;
        if(scar>=37 && scar<=40)return scar==40?3:6;
    }
    if(noise<12 && shade<5)shade++;
    if(noise>86 && shade>3)shade--;
    return shade;
}

static int tenement_drain(int x,int y) {
    /* Run the pipe down the masonry, turn it out above the curb.
     * Leave the cobbles and the road layer free to scroll. */
    static const unsigned char barrel[]={5,4,2,1,2,3,3,4,5,15};
    if(y<0 || y>186 || x<0)return 0;
    int foot=y>160?(y-160)/2:0;
    int u=x-8-foot;
    if(y>=175) {
        int dx=x-22, dy=y-178;
        if(dx*dx+dy*dy*3<44)return dy<0?5:15;
        if(dx*dx+dy*dy*3<68)return dy<=0?2:4;
        if(y>=181 && y<186 && abs(dx)<(186-y)*2)return 5;
        if(y>177)return 0;
    }
    if((y>=29&&y<=34)||(y>=103&&y<=108)||(y>=154&&y<=159)){
        int v=y<35?y-29:y<109?y-103:y-154;
        if(u>=-4 && u<=14){
            if(u<0 || u>9)return v==2 && (u==-2 || u==12)?2:5;
            return v==1?2:v==0||v>=4?5:barrel[u];
        }
    }
    if(u==3 && (y*7)%37<5)return 2;
    if(u>=0 && u<10)return y%53==20?4:barrel[u];
    if(u>=10 && u<=12)return 5;
    return 0;
}

/* The opening station, ruins and shops terminate at column zero.
 * Build their returns from map pixels. The camera only clips the
 * result, so panning cannot change which blocks form a window. */
static uint32_t facade_sample(const terrain_view *v,int x,int y) {
    terrain a=lookup(v,x>>4,y>>4);
    uint16_t cell[2]={a.tile,a.attr};
    return join_pixel(cell,x&15,y);
}

static uint32_t left_detail(const margin_column *c,int d,int y) {
    const terrain_view *v=&history[c->scene-1];
    int x=40-d;
    if(x<0 || x>=40 || y<0)return 0;
    const uint32_t *pens=s_pens[s_pal_bank];
    if(v->map==0x934b6){
        /* Upper sash. The original map ends halfway through the glass.
         * Reuse the matching left jamb and sill of the lower window. */
        int h=y-16;
        if(h>=52 && h<98 && x<21){
            int u=(x+4*((h/5)&1))%9;
            if(x<=5+(h>75?3:0) && (u==0 || h%5==0))return pens[0x113];
            return facade_sample(v,24+x,y);
        }
        if(h>=54 && h<98 && x>=21){
            if(h>=57 && x>=23)
                return facade_sample(v,x-23,h+56+16);
            return facade_sample(v,33+x%7,y);
        }
        if(h>=98 && h<160){
            if(x<31)return facade_sample(v,152+x,y);
            return facade_sample(v,33+(x-31),y);
        }
    }
    if(v->map==0x921f2){
        int h=y-16;
        /* Return pilaster and iron sill. Leave the train and the
         * rubble in front of it on the original sprite plane. */
        if(h>=0 && h<134){
            /* The arch ends on a narrow fluted upright. */
            if(x>=31){
                static const unsigned char post[]={6,10,8,7,9,6,9,8,10};
                if((h>=31 && h<=41) || (h>=120 && h<=128))
                    return pens[0x110+(int[]){6,11,13,14,10}[(h+4)%5]];
                return pens[0x110+post[x-31]];
            }
            return facade_sample(v,(h<40?99:48)+x,y);
        }
        if(h>=156 && h<195)
            return facade_sample(v,94+x,y);
    }
    if(v->map==0x92728){
        /* Stagger the brick courses where the plaster has broken away. */
        int h=y-48;
        if(h>=52 && h<=125){
            int b=(h-52)/5;
            static const int end[]={6,11,12,10,21,25,28,24,31,27,20,18,11,9,3};
            if(x<end[b] && h<102+(x/3)){
                int u=(x+5*(b&1))%11, j=(h-52)%5;
                int q=(x*11+h*7+x*h)%13;
                int p=j==0?(q<4?10:12):u==0?12:j==4?8:q<2?6:q>8?8:7;
                if(x+1==end[b] || ((b==4 || b==7) && x+4>=end[b]))p=q>5?10:11;
                return pens[0x150+p];
            }
        }
    }
    return 0;
}

static void draw_margins(uint32_t *row,int line,const margin_layer *layer) {
    if(layer->truss_x){
        static const unsigned char tip[9][8]={
            {11,10,11,11,10,10,11,0},{14,14,14,14,14,14,14,11},
            {12,12,12,12,12,12,12,14},{15,15,15,15,15,15,12,12},
            {15,14,14,14,14,13,12,15},{12,12,12,12,11,12,15,0},
            {12,11,12,15,15,15,0,0},{11,12,15,0,0,0,0,0},
            {12,15,0,0,0,0,0,0}};
        int j=line-layer->truss_y;
        if(j>=0 && j<9)for(int d=0;d<8 && layer->truss_x+d<ng_screen_w;d++){
            int c=tip[j][d];
            if(c)row[layer->truss_x+d]=s_pens[s_pal_bank][0x110+c];
        }
    }
    if(layer->zone){
        int y=layer->pass_y+line, pad=(ng_screen_w-320)/2;
        if(y>=0 && y<320) for(int d=0;d<48;d++){
            int x=layer->origin+(layer->direction>0?d:-1-d);
            if(x<0 || x>=ng_screen_w)break;
            if(x>=pad && x<pad+320) continue;
            uint16_t pen=zones[layer->zone-1][d][y];
            if(pen && pen<4096) row[x]=s_pens[s_pal_bank][pen];
        }
    }
    if (layer->custom) {
        int y=layer->pass_y+line;
        int pad=(ng_screen_w-320)/2;
        if(y>=0 && y<1360) for(int side=0;side<2;side++){
            for(int d=0;d<pad;d++) {
                int x=side ? pad+320+d : pad-1-d;
                uint16_t pen=layer->custom==2 ? (y<264 ? woods[side][d][y] : 0) : pass[side][d][y];
                if(layer->custom!=2 && side && y>=651 && y<784){
                    if(y<688 && layer->hub_pal[(y-640)/16])
                        pen=16*(layer->hub_pal[(y-640)/16]-1)+(pen&15);
                    else if(layer->custom==3)pen=wreck[d][y-651];
                    else if(y<688)pen=0x4ea;
                }
                if(pen && pen<4096) row[x]=s_pens[s_pal_bank][pen];
            }
        }
        return;
    }
    for (int j=0;j<layer->count;j++) {
        const margin_column *c=&layer->col[j];
        int y=c->top+line, t=(y>>4)-((c->top+NG_FIRST_VISIBLE)>>4);
        int skip=c->skip[t];
        for(int piece=0;piece<=(skip!=0);piece++) {
            const uint16_t *cell=piece?c->next[t]:c->cells[t];
            uint16_t attr=cell[1];
            uint32_t code=cell[0] | (((uint32_t)attr<<12)&0xF0000u);
            if (!code && !attr) continue;
            if (lspc_animation_enabled()) {
                if (attr & 8) code=(code&~7u)|(lspc_anim_counter&7);
                else if (attr & 4) code=(code&~3u)|(lspc_anim_counter&3);
            }
            int ty=(y&15)^((attr&2)?15:0);
            const uint8_t *px=s_spr+((size_t)(code&s_spr_tiles_mask)<<8)+ty*16;
            const uint32_t *pal=s_pens[s_pal_bank]+((attr>>8)<<4);
            int flip=attr&1;
            for (int p=piece?0:skip;p<(piece?skip:16);p++) {
                int x=c->sx+p+piece*16-skip;
                if (x<c->clip_left || x>=ng_screen_w) continue;
                int color=px[flip?15-p:p];
                if (color) row[x]=pal[color];
            }
        }
        if(c->join_dir[t]) join_strip(row,c,t,y);
        if(c->scene){
            for(int x=c->sx;x<c->sx+16 && x<c->origin;x++){
                if(x<0)continue;
                uint32_t pixel=left_detail(c,c->origin-x,y);
                if(pixel)row[x]=pixel;
            }
        }
        if(c->finish){
            int pad=(ng_screen_w-320)/2;
            for(int x=c->sx;x<c->sx+16 && x<ng_screen_w;x++){
                if(x<pad+320 || x<c->origin)continue;
                int d=x-c->origin;
                int pen=c->finish==3?tenement_drain(d,y):boss_casting(d,y,c->finish==2);
                if(pen)row[x]=s_pens[s_pal_bank][16*(c->finish==3?0x3d:(c->metal?c->metal:0x5e))+pen];
            }
        }
    }
}

static void draw_sprites(int scanline, uint32_t *row) {
    int x = 0, y = 0, rows = 0, zoom_y = 0, zoom_x = 0, drawn = 0;
    /* Keep the hardware budget for game sprites. Extra scenery is
     * presentation only and is drawn separately. */
    int max_per_line = 96;

    int active = 0, previous_active = 0;
    int64_t start = ng_frame_start + scanline * NG_CLOCKS_PER_LINE + NG_RASTER_SHIFT;
    int dot = 2 * ng_cpu_factor;
    for (int n = 0; n < 381; n++) {
        if(ms2_cart){
            if(slot_for[n])edge_draw(&planes[slot_for[n]-1],scanline,row);
            if(n==1)ms2_draw(&ms2_plane[0],scanline,row);
            if(n==33)ms2_draw(&ms2_plane[ms2_town?2:1],scanline,row);
            if(ms2_side_n && n>=65)ms2_side_draw(n,scanline,row);
            if(n==193)ms2_draw_props(scanline,row);
            if(n==161 && ms2_town){
                draw_fringe(scanline,row,1);
                ms2_dome_front(scanline,row);
            }
            if(n==161 && !ms2_town)ms2_draw(&ms2_plane[2],scanline,row);
        } else if (at_slot[n]) draw_margins(row,scanline,at_slot[n]);
        /* The fast VRAM sequencer has five list slots per four dots.
         * A selected column consumes a write slot after the next probe.
         * A chain inherits eligibility even if the Y word changes later. */
        int slot = n + drawn - previous_active;
        previous_active = active;
        int parse_dot = 4 * (slot / 5) + 2 + ((slot % 5) >= 2);
        uint16_t test = lspc_sprite_at(0x200 + n, start - 2 * NG_CLOCKS_PER_LINE + dot * parse_dot);
        if (!(test & 0x40))
            active = (test & 63) && on_line(scanline, 512 - (test >> 7), test & 63);
        if (!active) continue;
        if (drawn >= max_per_line) break;
        int64_t fetch = start - NG_CLOCKS_PER_LINE + dot * (4 * drawn++);
        uint16_t zoom = lspc_sprite_at(n, fetch);
        uint16_t ctl = lspc_sprite_at(0x200 + n, fetch + dot);
        if (ctl & 0x40) {
            x = (x + zoom_x + 1) & 0x1FF;
            zoom_x = (zoom >> 8) & 0x0F;
        } else {
            y = 0x200 - (ctl >> 7);
            x = lspc_sprite_at(0x400 + n, fetch + dot) >> 7;
            zoom_y = zoom & 0xFF;
            zoom_x = (zoom >> 8) & 0x0F;
            rows = ctl & 0x3F;
        }
        int sprite_line = (scanline - y) & 0x1FF;
        int sx = screen_x(x);
        if ((ms2_cart || (!stale_slot[n] && !wrapped_strip(n,x,rows))) && (sx < ng_screen_w || sx > 0x1F0))
            draw_column(row, n, sx, sprite_line, rows, zoom_y, zoom_x, NULL);
        for (int e = s_extra_at[n]; e < s_extra_at[n + 1]; e++) {
            int ex = screen_x(s_extra[e].x);
            if (ex < ng_screen_w || ex > 0x1F0)
                draw_column(row, n, ex, sprite_line, rows, zoom_y, zoom_x, &s_extra[e]);
        }
    }
    if(ms2_cart)draw_fringe(scanline,row,0);
}

/* The FIX map is fetched four pixels at a time while the line
 * is being displayed. Keep each half's value until its fetch strobe.
 * CPU timestamps are in main-CPU clocks, not host wall time. */
static struct {
    int bios, shadow;
    uint32_t pens[256], backdrop;
    int64_t start;
} fix_line;

static void draw_fix(int scanline, uint32_t *row) {
    const uint32_t *pens = fix_line.pens;
    const uint8_t *gfx = fix_line.bios ? s_fix_bios : s_fix_cart;
    size_t tiles = fix_line.bios ? 0x20000 / 32 : s_fix_cart_tiles;
    int y = scanline & 7;
    row += (ng_screen_w - NG_SCREEN_W) / 2;     /* the fix layer covers only the hardware width */
    /* Games blank columns 0 and 39, which CRTs hid in the overscan; with
     * margins they would be bars down the middle of the picture. */
    int first = ng_screen_w > NG_SCREEN_W ? 1 : 0, last = ng_screen_w > NG_SCREEN_W ? 39 : 40;
    /* NGH-241 wipes use three FIX columns per opacity level. Carry the
     * moving gradient past both sides, without duplicating text or HUD. */
    if(ms2_cart && !ng_raw_wide && first && !fix_line.bios && tiles>0x4e8){
        int begin=-1,end=-1,a=0,b=0,closed=0;
        for(int col=1;col<39;col++){
            int v=lspc_fix_at(col*32+(scanline>>3),fix_line.start+(9+8*col)*2*ng_cpu_factor);
            if(!v)closed++;
            if(v>=0x4e0 && v<=0x4e8){
                if(begin<0){begin=col;a=v-0x4e0;}
                end=col;b=v-0x4e0;
            }
        }
        if(closed==38 || begin>=0){
            int margin=(ng_screen_w-320)/2,extra=(margin+7)/8;
            int step=b==a ? (closed ? (begin+end<39?-1:1) : (begin+end<39?1:-1)) : b>a?1:-1;
            for(int side=0;side<2;side++){
                for(int col=side?39:-extra;col<(side?40+extra:1);col++){
                    int q=side?b+step*((col-end+2)/3):a-step*((begin-col+2)/3);
                    if(closed==38)q=-1;
                    if(q>8)continue;
                    const uint8_t *px=gfx+(q<0?0:0x4e0+q)*64+y*8;
                    for(int i=0;i<8;i++){
                        int x=8*col+i;
                        if(x>=-margin && x<320+margin && px[i])row[x]=pens[px[i]];
                    }
                }
            }
        }
    }
    for (int col = first; col < last; col++) {
        for (int half = 0; half < 2; ++half) {
            int64_t fetch = fix_line.start + (9 + 8 * col + 4 * half) * 2 * ng_cpu_factor;
            uint16_t e = lspc_fix_at((col << 5) + (scanline >> 3), fetch);
            uint32_t code = e & 0x0FFF;
            if (code >= tiles) continue;
            const uint8_t *px = gfx + code * 64 + y * 8;
            const uint32_t *pal = pens + ((e >> 12) << 4);
            for (int i = half * 4; i < half * 4 + 4; i++)
                if (px[i]) row[col * 8 + i] = pal[px[i]];
        }
    }
}

/* How to Play combines its framed demo and repeating wallpaper in
 * one map. Continue only the wallpaper beyond the hardware viewport.
 * Its unobstructed 9 x 5 pattern spans the first and last tile rows. */
static void tutorial_border(int line, uint32_t *row, uint32_t backdrop) {
    static int base;
    int pad=(ng_screen_w-NG_SCREEN_W)/2;
    if (pad<=0) return;
    if (!line) {
        base=0;
        for (int n=1;n<=361;n++) {
            if (lspc_vram[n*64]!=0xdf5a ||
                lspc_vram[n*64+2]!=0xdf62 ||
                lspc_vram[(n+8)*64]!=0xdf7c ||
                lspc_vram[(n+19)*64+2]!=0xdf90) continue;
            base=n;
            break;
        }
    }
    if (!base) return;
    int phase=((line>>4)+1)%5;
    for (int side=0;side<2;side++) {
        int start=side?pad+NG_SCREEN_W:0;
        for (int x=start;x<start+pad;x++) {
            int u=(x-pad+144)%144;
            int col=u>>4;
            int n=base+col+(phase && col?9:0);
            int t=phase?10+phase:0;
            /* The top copy has a rule at its foot and the lower
             * copy has the panel rim at its head. Use the clean halves. */
            if (phase==1 && (line&15)<8) { n=base+col; t=1; }
            int addr=64*n+2*t;
            int flags=lspc_vram[addr+1];
            unsigned tile=lspc_vram[addr]|((flags&0xf0)<<12);
            int ink=s_spr[((tile&s_spr_tiles_mask)<<8)+16*(line&15)+(u&15)];
            row[x]=ink?s_pens[s_pal_bank][(flags>>8)*16+ink]:backdrop;
        }
    }
}

#include "menu.h"
void video_render_line(int line, uint32_t *row) {
    int scanline = line + NG_FIRST_VISIBLE;
    uint32_t backdrop = s_pens[s_pal_bank][0xFFF];
    if (line == 0 && ms2_cart) { ms2_prepare(); edge_prepare(); ms2_resolve_layers(); ms2_prepare_props(); ms2_side_prepare(); actor_frame(); }
    else if (line == 0 && !ng_raw_wide) { collect_extra(); prepare_margins(); }
    for (int i = 0; i < ng_screen_w; i++) row[i] = backdrop;
    /* Late foreground uploads can land just after line zero. Refit when
     * the central sprite fetches first observe those new coordinates. */
    if(ms2_cart && !ng_raw_wide && ng_screen_w>320 && edge_changed(line)){
        edge_prepare(); ms2_resolve_layers();
        ms2_prepare_props(); ms2_side_prepare();
    }
    // The market uses separate sprite rings from the general map fitter.
    // Follow late uploads from the same fetch window as the center.
    if(ms2_cart && ms2_p && !ng_raw_wide && ng_screen_w>320 && line>0 && line<128){
        int refresh=line==12 && ms2_plane[2].valid;
        for(int k=0;k<3 && !refresh;k++){
            MS2Plane *p=ms2_plane+k;
            if(!p->valid)continue;
            int col=p->origin+9;
            int n=ms2_town && k==2?ms2_town_slot(col):p->ring+(col&31);
            int ctl=lspc_vram[0x8200+n];
            if(!(ctl&63) || (ctl&64))continue;
            int cy=(((512-(ctl>>7)+128)&511)-128)-(p->height-(ctl&63))*16;
            if(ms2_x(n)==p->x+144 && (cy==p->y || ms2_town))continue;
            int64_t t=ng_frame_start+(scanline-1)*NG_CLOCKS_PER_LINE+NG_RASTER_SHIFT;
            refresh=lspc_sprite_at(0x200+n,t)==ctl &&
                    lspc_sprite_at(0x400+n,t)==lspc_vram[0x8400+n];
        }
        if(refresh){ms2_prepare();ms2_resolve_layers();ms2_prepare_props();ms2_side_prepare();}
    }
    wide_menu_line(2,line,row,1);
    draw_sprites(scanline, row);
    fix_line.start = ng_frame_start + scanline * NG_CLOCKS_PER_LINE + NG_RASTER_SHIFT;
    fix_line.bios = s_fix_use_bios;
    fix_line.shadow = s_shadow;
    fix_line.backdrop = backdrop;
    memcpy(fix_line.pens, s_pens[s_pal_bank], sizeof fix_line.pens);

}

#include "demo_hold.inc"
void video_finish_line(int line, uint32_t *row) {
    draw_fix(line + NG_FIRST_VISIBLE, row);
    if (!ms2_cart && !ng_raw_wide) tutorial_border(line,row,fix_line.backdrop);
    wide_menu_line(2,line,row,0);
    if(fix_line.shadow) for(int i=0;i<ng_screen_w;i++) row[i]=0xff000000u|((row[i]>>1)&0x7f7f7fu);
    if(line==NG_SCREEN_H-1)ms2_demo_end(row);
}