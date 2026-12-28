// The loading bay. Extends the storm in the sky plane, and the truck, silhouette, runway and cable in the
// playing-field plane.
static int x_storm_detail(const EdgeMap *p, int u, int y, uint32_t *px) {
    unsigned map = p->m.map;
    int c;
    if (map == 0x35c0e0 && u >= 480 && u < 544 && y < 144) {
        int d = u - 479;
        unsigned n = (unsigned)(d * 1951 + y * 11447 + d * y * 43);
        n = (n ^ (n >> 6)) * 2654435761u;
        int grit = ((n >> 26) & 15) * 3 / 4 + 2;
        if (y >= 122) {
            // Fading haze immediately above the live fire.
            c = x_market_tex(map, 14, 406 + d, y);
        } else {
            static const signed char crest[17] = {0, 0, 2, 2, 1, 0, -3, -4, -2, 0, -1, -2, -5, -6, -5, -3, -4};
            static const signed char shelf[17] = {0, 1, 1, 0, -1, 0, 2, 1, 0, -3, -4, -3, -2, 1, 2, 1, -1};
            int j = d >> 2, a = d & 3;
            int m = (crest[j] * (4 - a) + crest[j < 16 ? j + 1 : 16] * a) >> 2;
            int b = (shelf[j] * (4 - a) + shelf[j < 16 ? j + 1 : 16] * a) >> 2;
            int lift = (d * 11 + d * d / 4) / 32;
            int top = y - 39 + d / 4 - m, mid = y - 78 + lift - b, low = y - 97 + lift * 3 / 4 - m;
            int shade = 1;
            if (top < 13) {
                shade = 18;
                if (top < -9) shade = 10;
                if (top >= -9 && top < -3) shade = 27;
                if (top >= -3 && top < 5) shade = 42 - abs(top);
                if (top >= 5) shade = 33 - (top - 5) * 4;
            }
            // The narrow hooked highlight at the lower tip of the upper cloud turns and thins out toward the rim.
            int hook = abs(y - 48 - d / 2 - b);
            if (d < 18 && hook < 4) {
                int level = 54 - hook * 10 - d * 2;
                if (level > shade) shade = level;
            }
            if (mid > -20 && mid <= 9) {
                int ridge = mid + ((n >> 21) & 1);
                int level = ridge < -9 ? 16 + ridge / 2
                    : ridge < -2       ? 43 + ridge * 3
                    : ridge < 3        ? 57 - abs(ridge) * 4
                                       : 60 - ridge * 6;
                if (d > 8) level -= (d - 8) / 2;
                if (level > shade) shade = level;
            }
            if (low >= -10 && low < 15) {
                int level = low < 0 ? 40 + low * 4 : 42 - low * 3;
                if (d > 16) level -= (d - 16) / 3;
                if (level > shade) shade = level;
            }
            if (y >= 110) shade += (y - 110);
            if (d < 6) {
                int seam = x_market_tex(map, 14, 479, y + lift);
                if (seam >= 0x20a && seam <= 0x20f) shade = ((0x20f - seam) * 16 * (6 - d) + shade * d + 3) / 6;
            }
            int v = (shade + grit) >> 4;
            c = 0x20f - (v > 4 ? 4 : v);
        }
    } else if (map == 0x35b420 && u >= 640 && u < 704) {
        int d = u - 640;
        unsigned n = (unsigned)(d * 719 + y * 8983 + d * y * 67) * 2654435761u;
        int grain = n >> 29;
        int lip = 193 + (d + 2) / 6;
        int base = 214 - (d + 4) / 14;
        if (y < lip) return 1;
        if (y < base && d < 13) {
            // Recessed tailgate edge with two narrow iron bands.
            if (y == lip)
                c = d < 11 ? 0x235 : 0x232;
            else if (y == lip + 1)
                c = 0x232;
            else if (d == 9 || d == 10)
                c = grain > 5 ? 0x235 : 0x233;
            else if (d >= 11)
                c = 0x238;
            else
                c = grain < 4 ? 0x238 : grain < 7 ? 0x231 : 0x232;
        } else if (y < 216) {
            int rim = 211 + (d > 24 ? 1 : 0) + ((d + 1) >> 4);
            if (d >= 13 && y < rim) return 1;
            c = grain < 3 ? 0x231 : 0x232;
        } else if (y < 226) {
            int v = y - 216;
            c = v < 1 ? 0x232 : v < 2 ? 0x233 : v < 3 ? 0x234 : v < 6 ? 0x235 : 0x236;
            if (grain >= 6) c++;
            if (y == 225 && d >= 16 && d < 35) c += 2;
        } else if (y < 230) {
            int rim = (d + 2) % 31;
            if (y == 226)
                c = rim <= 4 ? 0x236 : (rim < 8 ? 0x23c : rim < 24 ? 0x23d : 0x23c);
            else if (y == 227)
                c = rim < 4 ? 0x23d : rim < 8 ? 0x23e : grain < 2 ? 0x23e : 0x23f;
            else
                c = (grain < (y == 228 ? 2 : 7)) ? 0x23e : 0x23f;
        } else {
            // Two diagonal lengths of foreground cable, with the same highlight, bevel, dark underside and perspective
            // as at map x 639.
            // Its lines are the lines of the game's own cable, read from its tiles.
#define CABLE(t, x, y) s_spr[((size_t)((t) & s_spr_tiles_mask) << 8) + 16 * (y) + (x)]
            int z = y + (d + 2) / 5;
            if (z >= 247) {
                int r = z - 247;
                c = 0x230 +
                    (r < 9                     ? CABLE(0x4ef3c, 14, 7 + r)
                            : r < 17           ? CABLE(0x4ef3d, 15, r - 9)
                            : r == 18          ? 9
                            : r > 18 && r < 26 ? CABLE(0x4ef3d, 14, r - 11)
                                               : 1);
#undef CABLE
                if ((r == 4 || r == 9 || r == 10) && grain == 7) c--;
                if (r == 0 && grain < 4) c = 0x234;
            } else {
                int row = y + (d + 2) / 8;
                static const unsigned char shoulder[] = {13, 13, 14, 14, 13, 13, 13, 12, 12, 11, 11, 3, 3, 2, 2, 1, 1};
                if (row > 246) row = 246;
                int l = shoulder[row - 230];
                if (l >= 11 && grain < 2 && d > 2) l++;
                if (l > 11 && grain > 6) l--;
                if (l < 4 && grain == 7) l++;
                if (y == 230 && d < 4) l = 13;
                if (y == 231 && d < 4) l = 13;
                c = 0x230 + l;
            }
        }
    } else
        return 0;
    if (c) *px = s_pens[s_pal_bank][c];
    return 1;
}

// The boards in front of the dock doorway (rows 275 to 287), past the map's end. Their joints repeat every 64 pixels,
// but the doorway's shade doesn't. The 4:3 picture ends in the shade, just where the next joint begins. The plank
// before that joint goes on in its own tones, the joint runs on down, and the plank after it lies in the shade too,
// without snow.
static int dock_boards(unsigned map, int height, int u, int y) {
    static const short joint[13] = {3819, 3824, 3828, 3833, 3836, 3839, 3843, 3848, 3852, 3856, 3861, 3865, 3869};
    int d = u - joint[y - 275], k;
    if (d < 0) {
        k = x_market_tex(map, height, 3839 - (u - 3840) % 24, y) & 15;
        if (k < 9) k = 11;
        if (d >= -10 && d < -3) k = 12;
        if (d == -1) k = 10;
    } else if (d < 4)
        k = y < 279 || d == 1 || d == 2 ? 9 : 10;
    else {
        int c = x_market_tex(map, height, u - 64, y);
        k = c >> 4 == 0x35 ? c & 15 : 11;
        if (y < 279)
            k = k >= 4 && k <= 7 && d < 9 ? 11 : k == 9 ? 9 : 10;
        else if ((k >= 4 && k <= 7) || k == 13)
            k = 12;
        else if (k == 12)
            k = d > 12 ? 11 : 12;
        else if (k < 9 || k > 13)
            k = 11;
    }
    return 0x350 | k;
}

// All lookups below refer to X map coordinates in the latched plane. The two playfield maps end at a padded hangar and
// a looping belt.
static int mouth_wall(int u, int y, uint32_t *pixel);

static int x_six_edge(EdgeMap *p, int u, int y, uint32_t *px) {
    int x, d = -u - 1;
    if (p->m.map == 0x35c0e0 || p->m.map == 0x35b420) {
        if (x_storm_detail(p, u, y, px)) return 1;
        // At the initial wipe the cave precedes the parallax sky. The map's first eight columns, never in the 4:3
        // picture, are unfinished: the rock joins on column eight.
        if (p->m.map == 0x35b420 && u < 8 && u >= -48 && (u < 0 || y < 136)) {
            int d = -u, v = u + 48, z = y;
            int lip = d > 0 ? 138 - d / 3 : 138;
            if (mouth_wall(u, y, px)) return 1;
            if (y < lip) {
                z = y + 2;
            } else if (y < lip + 14) {
                v = (u + 48) % 12;
                z = 138 + y - lip + (v >> 2);
            } else {
                v = (y < 216 ? 129 : 240) + u;
                z = y + ((y < 218) ? ((218 - y) * d) / 210 : 0);
            }
            int c = x_market_tex(p->m.map, p->m.height, v, z);
            if (c) *px = s_pens[s_pal_bank][c];
            return 1;
        }

        if (p->m.map == 0x35c0e0 && u >= 480 && u < 544)
            x = u - 128;
        else if (p->m.map == 0x35c0e0 && u < 0 && u >= -48)
            x = u + (y < 144 ? 64 : 128);
        else
            return 0;
    } else if (u >= 2192 && u < 2240 && ((p->m.map == 0x34dcb0 && y >= 400) || p->m.map == 0x354770)) {
        // At the spillway, the 3 exposed columns end above the water. The live 8-column wave cycle goes on there.
        x = u + 128;
    } else if (u < 0 && u >= -48) {
        switch (p->m.map) {
        case 0x34dcb0:
            if (y < 288) return 1;
            if (y < 352) {
                x = d * 4 / 5;
                if (y < 314 - d / 6) return 1;
                if (y < 340) y += ((x + d) * 2 / 10) * (340 - y) / 26;
            } else if (y < 402) {
                x = u + 64;
                y += 2;
            } else
                x = u + 65;
            break;
        case 0x354770:
            x = u + (y < 16 ? 65 : 48);
            break;
        case 0x358220:
            x = u + (y < 64 ? 240 : 128);
            break;
        default:
            return 0;
        }
    } else if (p->m.map == 0x34dcb0 && u >= 3840 && u < 3888) {
        // The map ends inside the dock doorway, a little past its middle (3828.5; for the door itself see
        // side_submit). The lintel, the floor and the bricks above go on; the right jamb is the left one turned round.
        // The boards and their slanting joints repeat every 64 pixels.
        if (y >= 275)
            x = u - 64;
        else if (y < 176)
            x = u - 48;
        else if (u >= 3869)
            x = 7657 - u;
        else if (y >= 192 && y < 220)
            x = 3833 + (u - 3840) % 7; // The wall beside the sign, so that there is no second sign
        else
            x = u - 48;
    } else
        return 0;
    int c = p->m.map == 0x34dcb0 && u >= 3840 && y >= 275 && y < 288 ? dock_boards(p->m.map, p->m.height, u, y)
                                                                     : x_market_tex(p->m.map, p->m.height, x, y);
    if (c) *px = s_pens[s_pal_bank][c];
    return 1;
}
