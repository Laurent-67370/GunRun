#include "sphinx.inc"

// Temple entrance and stairwell. All geometry is in the matched plane's coordinate space. Palette lookup preserves
// fades and day/night effects.
static unsigned temple_tex(unsigned base, int height, int x, int y) {
    if (x < 0 || y < 0 || y >= height * 16) return 0;
    unsigned a = base + 4 * ((x >> 4) * height + (y >> 4));
    unsigned tile = ms2_word(a), attr = ms2_word(a + 2);
    tile |= (attr & 0xf0) << 12;
    if (lspc_animation_enabled()) {
        if (attr & 8)
            tile = (tile & ~7u) | (lspc_anim_counter & 7);
        else if (attr & 4)
            tile = (tile & ~3u) | (lspc_anim_counter & 3);
    }
    int tx = (x & 15) ^ ((attr & 1) ? 15 : 0), ty = (y & 15) ^ ((attr & 2) ? 15 : 0);
    int ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * ty + tx];
    return ink ? 16 * (attr >> 8) + ink : 0;
}

// Keep the bevel and the 32-pixel sloping slab joints in phase. The rear end of a joint starts in the shadow of the
// original cut.
static unsigned tower_slab(const EdgeMap *p, int u, int y) {
    int source = u < 208 ? 208 + ((u - 208) & 31) : u;
    int x = u - 168, h = y - 1040;
    if (x < 40 && h >= 135 && h <= 172) {
        // Follow the shadow at the back of the tread along its actual downward-right slope. Move the previous bevel
        // four pixels inwards to leave room for its highlight before the join.
        if (h <= 147 && x >= h - 106 && x <= h - 100) {
            int sx = x + 146 - h;
            if (sx >= 40 && sx <= 46) return temple_tex(p->m.map, p->m.height, 168 + sx, 1190);
        }
        int edge = h - 134;
        if (h >= 144 && x <= edge) {
            // The first four pixels take the front bevel, not the trailing one at 236..239, which would leave a
            // clipped second joint.
            source = x < 4 ? 212 + x : 208 + ((x - 4) & 31);
        }
        if (h >= 144 && x > edge) {
            int span = h - 148;
            if (span < 1) span = 1;
            if (span > 10) span = 10;
            int shade = (40 - x) + (h & 1);
            if (shade > span) shade = span;
            int inset = (x * 7 + h * 3 + x * h) % shade;
            source = 208 + inset;
            if (h < 150 && x < 38 - (150 - h)) source = 208 + ((x + 4) & 15) + 12;
        }
        if (h < 144 && x < 40) source = 208 + ((x + 4) & 15) + 12;
    }
    return temple_tex(p->m.map, p->m.height, source, y);
}

#include "terraces.inc"

static int temple_edge(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    // Mission 2, upper landing, camera x=496. The original frieze has different phases on the two steps. The complete
    // upper run matches the last twelve source pixels at (-176,-32); the lower at (-128,0). Sample those exact slabs,
    // including diagonals and carved faces.
    if (p->m.descriptor == 0xc7a5a && u >= 816 && u < 856 && y >= 916 && y < 1016) {
        unsigned c = y < 964 ? temple_tex(p->m.map, p->m.height, u - 176, y - 32)
                             : temple_tex(p->m.map, p->m.height, u - 128, y);
        if (c) *pixel = s_pens[s_pal_bank][c];
        return 1;
    }
    // This eight-pixel fragment belongs to a distant shaft. Keep the parallax wall visible at the last column of the
    // upper landing.
    if (p->m.descriptor == 0xc7a5a && u >= 848 && u < 856 && y >= 1024 && y < 1200 && p->x >= -496) return 1;
    if (tower_steps(p, u, y, pixel)) return 1;
    if (p->m.descriptor == 0xc7a5a && u >= 168 && u < 208 && y >= 1168 && y < 1232) {
        unsigned c = tower_slab(p, u, y);
        if (c) *pixel = s_pens[s_pal_bank][c];
        return 1;
    }
    if (p->m.descriptor == 0xc7a5a && u >= 216 && u < 256 && y >= 1952 && y < 2032) {
        unsigned c = (y >= 1970 && y <= 1996) ? tower_slab(p, u - 32, y - 784)
                                              : temple_tex(p->m.map, p->m.height, u + (u < 224 ? 64 : 32), y);
        if (c) *pixel = s_pens[s_pal_bank][c];
        return 1;
    }
    // The mine's stationary prop layer ends at column 64. Its following columns are unrelated artwork with a different
    // palette. Let the scrolling 51-row terrain continue into the right margin.
    if (p->m.map == 0x22e9b0 && u >= 1024) return 1;
    // Mission 2's bank ends in water; its repeat would start with half a rock. The wall's own ground is behind it.
    if (p->m.map == 0x225db0 && u >= 640) return 1;
    if (p->m.map == 0x2260a0 && u >= 2720 && u < 2768) {
        int x = u - 2720;
        // The tomb map ends in two blank columns. Follow the shadow behind the jamb, then the sand slope and the stone
        // lintel.
        // The last two columns only: more of them would show as a row of teeth.
        int v = 2718 + (x & 1), z = y;
        if (y >= 178 && y < 239) {
            z = y - x / 4 < 178 ? 178 : y - x / 4;
        } else if (y >= 239) {
            v = 2711 + x % 9;
            z -= (u - v) / 6;
        }
        unsigned c = temple_tex(p->m.map, p->m.height, v, z);
        if (c) *pixel = s_pens[s_pal_bank][c];
        return 1;
    }
    int pal = 0;
    if (p->m.map == 0x2259f0 && u < 0 && u >= -48) {
        pal = temple_tex(0x2259f0, 8, u + 256, y); // The sky repeats every 256 pixels
    } else if (p->m.map == 0x224e2c && u < 0 && u >= -48) {
        int q = y >= 118 && y < 256 ? sphinx_left[y - 118][u + 48] : 0;
        if (!q) return 1;
        pal = 0x250 + q;
    } else if (p->m.map == 0x224e2c && u >= 256 && u < 640 && y >= 192) {
        pal = temple_tex(0x225db0, 4, u, y - 192);
    } else if (p->m.map == 0x224e2c && u >= 640) {
        int x = u - 640;
        if (y < 64) {
            // The shaded side of the ruin's pillar goes on in its own grain, with a joint now and then, to a chipped edge.
            int edge = 11 - (y * 5 / 9 % 4 == 0) - (y / 3 % 5 == 2);
            if (y > 2 && x < edge) {
                pal = temple_tex(0x224e2c, 16, 632 + (x & 7), y);
                if ((y % 17 == 6 || x == edge - 1) && (pal & 15) < 6) pal++;
            } else
                pal = temple_tex(0x2259f0, 8, x + 206, y);
        } else if (y < 203 - x / 5) {
            // Chipped masonry, dark faces and narrow mortar joints.
            int v = y - 64 + x / 3;
            int seam = (v + 1) % 18;
            int d = (x + ((v + 1) / 18 % 2 ? 10 : 3)) % 27;
            int noise = ((x * 77 + y * 31 + x * y * 7) ^ ((x + y) * 19)) & 63;
            pal = 0x278;
            if (x >= 6) {
                if (seam == 0 || d == 0)
                    pal = 0x279;
                else if (seam == 1 || d == 1)
                    pal = 0x277;
                else if (noise < 6)
                    pal = 0x277;
                if (x > 30 && seam >= 2 && d >= 2 && noise < 31) pal = 0x277;
            }
            if (y == 64) pal = 0x275;
            if (y > 198 - x / 5) pal = 0x279;
        } else {
            int ground = temple_tex(0x225db0, 4, 512 + x, y - 192);
            pal = ground ? ground : 0x27d;
        }
    } else if (p->m.map == 0x2260a0 && u < 0) {
        int v = y - 576;
        if (u < -48) return 1;
        if (v - u < 109 && v >= 0) {
            int step = u < -32 ? 64 : 32;
            pal = temple_tex(0x2260a0, 51, u + step, y + step);
        } else {
            int d = -u, z = v + d;
            int noise = ((d * 53 + v * 71 + d * v * 5) ^ ((d + v) * 9)) & 63;
            int ink = z < 116 ? 6 : z < 128 ? 7 : z < 147 ? 8 : 9;
            if (z > 104 && noise < 27 && ink > 6) ink--;
            if (z > 142 && z < 196 && d > 9 && v > 104) {
                int a = d - (176 - v) / 5;
                if (a >= 3 && a <= 5) ink = 7;
                if (a == 6 || a == 21) ink = 6;
                if (a > 6 && a < 21) ink = noise > 15 ? 8 : 7;
            }
            // Close the barrel rim and its metal hoops against the wall.
            if (v >= 144 && v < 200 && d <= 4) {
                int cap = v - 144;
                if (cap < 6 && (d == 1 || cap >= d - 1)) {
                    ink = cap == d - 1 ? 4 : cap == 5 ? 7 : 5;
                } else if (cap >= 6 && cap < 54 && d < 4) {
                    ink = d == 3 ? 9 : d == 2 ? 8 : 7;
                    if (cap == 16 || cap == 20 || cap == 40) ink = 6;
                    if (cap == 17 || cap == 21 || cap == 41) ink = 8;
                }
            }
            if (v >= 197 - d / 4) {
                int floor = v - 197 + d / 4;
                ink = floor < 5 ? 8 : floor < 10 ? 7 : 8;
                if (noise < 14) ink--;
                if (floor > 19 || noise > 48) ink = 9;
            }
            pal = 0x160 + ink;
        }
    } else
        return 0;
    if (pal) *pixel = s_pens[s_pal_bank][pal];
    return 1;
}
