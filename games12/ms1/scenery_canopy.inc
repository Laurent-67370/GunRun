// The canopy, painted over the pens of the map.
if (i == 1) {
    // Distant brown rock face, tree crossing the gap, palm fronds in three planes.
    for (int x = -48; x < 0; x++)
        for (int y = 8; y < 264; y++) {
            int h = y + x / 2;
            int p = 0x16d;
            if (h > 17 && h < 69) p = (sr_rnd(11) < 4 ? 0x16c : 0x16d);
            if (y >= 151) p = (sr_rnd(9) < 3 ? 0x17d : 0x17f);
            if (y >= 192) p = sr_rnd(10) < 3 ? 0x1be : 0x1bf;
            AT(x, y) = p;
        }
    for (int n = 0; n < 15; n++) {
        int x = -52 + sr_rnd(43), y = 31 + sr_rnd(39);
        int length = 3 + sr_rnd(10);
        for (int k = 0; k < length; k++) {
            int j = y + k / 2;
            sr_dot(x + k, j, 0x16b);
            sr_dot(x + k, j + 1, sr_rnd(2) ? 0x16b : 0x16c);
            sr_dot(x + k, j + 2, 0x16c);
            if (sr_rnd(3) == 0) sr_dot(x + k, j - 1, 0x16a);
        }
    }
    POLY(0x165, {-45, 10}, {-40, 11}, {-35, 51}, {-25, 76}, {-24, 96}, {-18, 139}, {-12, 166}, {-24, 167}, {-33, 95},
        {-38, 57});
    STROKE(0x167, {-41, 18}, {-36, 53}, {-26, 78}, {-24, 105}, {-16, 151});
    STROKE(0x16b, {-26, 76}, {-25, 89}, {-23, 96}, {-21, 102});
    STROKE(0x16c, {-21, 131}, {-15, 111}, {-4, 99});
    for (int j = 0; j < 18; j++) sr_fan(-50 + sr_rnd(50), 10 + sr_rnd(17), 0x160, 1 + sr_rnd(2));
    for (int j = 0; j < 20; j++) sr_fan(-52 + sr_rnd(52), 88 + sr_rnd(40), 0x160, 2);
    for (int j = 0; j < 8; j++) {
        int h = 77 + j * 2 + sr_rnd(7);
        sr_fan(-51 + j * 7, h, 0x160, 1 + sr_rnd(2));
    }
    for (int j = 0; j < 23; j++) sr_fan(-52 + sr_rnd(49), 171 + sr_rnd(47), 0x1b0, 3);
    for (int j = 0; j < 13; j++) sr_fan(-54 + sr_rnd(51), 243 + sr_rnd(12), 0x1b0, 2 + sr_rnd(2));
    for (int x = -48; x < 0; x++) {
        int h = 156 + (int)(4 * sin(x * .21));
        for (int y = h; y < h + 22; y++) AT(x, y) = 0x171 + sr_min(4, (y - h) / 4 + sr_rnd(2));
    }
    for (int j = 0; j < 9; j++) {
        int x = -49 + j * 6;
        sr_fan(x, 157 + (int)(4 * sin(x * .21)), 0x170, 1);
        sr_fan(x + 1, 170 + sr_rnd(6), 0x170, 2);
    }
    for (int j = 0; j < 7; j++) {
        int x = -48 + j * 7;
        STROKE(0x172, {x, 157}, {x - 2, 152}, {x - 6, 149});
        STROKE(0x171, {x + 2, 155}, {x + 4, 151}, {x + 6, 151});
    }
    // Retain authentic leaf clusters along irregular masks where the new bough emerges.
    for (int x = -48; x < 0; x++) {
        for (int y = 8; y < 264; y++) {
            int d = -1 - x;
            if (y < 33 + d / 3 + sr_rnd(6)) AT(x, y) = AT(97 + x, y + 4);
            if (y >= 61 && y < 141 && (d < 7 + sr_rnd(4) || y > 119 - d / 3 + sr_rnd(9)))
                AT(x, y) = AT(67 + x, y - 5 + d / 5);
            if (y >= 144 && y < 157 + (d / 5) + sr_rnd(6)) AT(x, y) = AT(75 + x, y - d / 7);
            if (y >= 172 + sr_rnd(9) && y < 244 + sr_rnd(6)) {
                int yt = y + (int)(5 * sin(d * .13));
                sr_P c = AT(112 + x, yt);
                if (c && (c & 15) < 10) AT(x, y) = c;
            }
            if (y >= 226 + (d % 7)) AT(x, y) = AT(66 + x, y - d / 5);
            if (y >= 59 && y < 123 && d > 5 && sr_rnd(7) == 0) AT(x, y) = 0x164 + sr_rnd(2);
        }
    }
    for (int j = 0; j < 23; j++) {
        int x = -51 + sr_rnd(50), y = 152 + sr_rnd(15);
        sr_leaf(x, y, -3 - sr_rnd(6), 5 + sr_rnd(5), 0x170, 1 + sr_rnd(2));
        sr_leaf(x, y, 4 + sr_rnd(4), 6 + sr_rnd(7), 0x170, 1 + sr_rnd(2));
    }
    for (int x = -48; x < -4; x++)
        for (int y = 165 + x / 6 + sr_rnd(3); y < 224; y++) {
            int h = y + (int)(3 * cos(.27 * x)) + 3;
            if ((AT(x, y) & 15) < 6 && sr_rnd(4) < 3) AT(x, y) = AT(66 + x, h);
        }
    for (int y = 8; y < 264; y++) {
        if (y >= 160 && y <= 215)
            for (int d = 1; d <= 8 + (y % 5); d++) AT(-d, y) = AT(27 - d, y - 4 + d / 3);
        if (y >= 148 && y < 161) AT(-1, y) = AT(1, y);
        if (y % 3 != 0) AT(-1, y) = AT(0, y);
    }
}
if (i == 2) {
    // The foreground tree finishes in a flared root. Leave a gap to the next pine.
    for (int x = 0; x < 48; x++)
        for (int y = 0; y < 272; y++) {
            int p = 0;
            if (y < 105) {
                int t = (y > 72 ? (y - 72) / 6 : 0);
                int edge = 15 + y / 30 + t;
                p = 0x411 + sr_min(5, 1 + y / 24);
                if (y < 53 && x < 14) p = AT(-1 - (x + 2 * y) % 6, y);
                if (x >= 11 && x < 14) p = 0x414;
                if (x >= 14 && x <= edge) p = 0x416;
                if (x == edge + 1) p = 0x413;
                if (x >= 36 - y / 20 && x < 46 + y / 36) p = x == 36 - y / 20 ? 0x416 : 0x418;
                if (x < 11 && y >= 53) p = AT(-1 - sr_rnd(4), y);
                if (y > 83 && x < 33) {
                    p = 0x410 + sr_clamp(5 - (y - 86) / 4, 2, 6);
                    if (y >= 91 && y < 98 && x < 17 - (y - 91)) p = 0x416;
                    if (y >= 94 && y <= 102 && x < 8 - (y - 94) / 2) p = 0x417;
                    if (y > 97 && x > 8) p = 0x412 + (sr_rnd(6) == 0);
                }
                if (x < 3 && y >= 81) p = AT(-1, y);
                if (x < 12 && y >= 99) p = AT(-1 - (x % 3), y);
            } else if (y < 130) {
                int h = y - (x + 2) / 5;
                if (h < 105)
                    p = 0x411 + sr_rnd(2);
                else if (h < 112)
                    p = 0x411 + sr_clamp((h - 106) / 2 + sr_rnd(2), 0, 4);
                else if (h < 123)
                    p = 0x3f4 + (sr_rnd(5) == 0);
                else if (h < 127)
                    p = 0x3f5 + (h - 122) / 2;
                else
                    p = 0x3ff;
                if (x < 7 && y <= 113) p = AT(-1 - x % 3, y - x / 4);
            } else if (y < 181) {
                int h = (y - 129) % 13;
                p = 0x3f0 + (int[]){15, 14, 12, 13, 13, 13, 14, 14, 13, 13, 14, 15, 15}[h];
                if (sr_rnd(5) == 0) p = 0x3fd + sr_rnd(3);
                if (y >= 175 + (x / 12)) p = 0x3f1 + sr_max(0, 4 - (y - 175));
            } else
                p = 0x401;
            AT(x, y) = p;
        }
    // Spruce boughs silhouetted in the haze.
    for (int j = 0; j < 9; j++) {
        int y = 16 + 7 * j + sr_rnd(3);
        for (int dir = -1; dir <= 1; dir += 2)
            for (int d = 0; d <= 3 + j; d++) {
                int x = 27 + dir * d;
                if (x <= 16 || x >= 34) continue;
                int v = y + d * 2 / 3 + sr_rnd(2);
                sr_dot(x, v, 0x413);
                sr_dot(x, v + 1, 0x415);
                if (sr_rnd(3)) sr_dot(x, v + 2, 0x416);
                if (!(d % 3)) sr_dot(x, v + 3, 0x415);
            }
    }
    for (int x = 0; x < 48; x++)
        for (int y = 104; y < 128; y++) {
            int d = y - 104 - x / 7;
            if (x >= 5 && d <= 4) sr_dot(x, y, d <= 1 ? 0x411 : 0x412 + (sr_rnd(4) == 0));
            if (d >= 6 && d < 14 && sr_rnd(4) == 0) sr_dot(x, y, 0x3f4);
            if (d >= 15 && x > 7) sr_dot(x, y, 0x3f0 + sr_min(7, 4 + (d - 15) / 3));
        }
    // Distant bark and gaps in the mist.
    for (int x = 0; x < 48; x++) {
        for (int y = 0; y < 104; y++) {
            if (x < 10 && y < 87) AT(x, y) = AT(-1 - (x + 14) % 20, y);
            if (x < 2 && y < 87) AT(x, y) = AT(-1 - x, y);
            if (x >= 32 && y < 103) {
                int a = 36 - y / 22 - sr_max(0, y - 89) / 3;
                if (x == a) AT(x, y) = 0x415;
                if (x == a + 1) AT(x, y) = 0x417;
                if (x == a + 2 || x == a + 3) AT(x, y) = 0x418;
                if (x == a + 4 && y % 23 < 16) AT(x, y) = 0x417;
                if (x >= a + 5 && x < 43) AT(x, y) = 0x418;
            }
            if (x >= 9 && x < 34 && y > 80 && y < 101) {
                int h = y + (int)(1.2 * sin(x * .23));
                AT(x, y) = AT(-62 + x % 11, h);
            }
        }
    }
    for (int y = 12; y < 80; y++) {
        sr_dot(26, y, 0x415);
        if (y > 57) sr_dot(27, y, 0x415);
    }
    for (int x = 0; x < 48; x++)
        for (int y = 145; y < 181; y++)
            if ((y + 2 * x) % 17 == 0 && sr_rnd(2)) sr_dot(x, y, 0x3fe);
    for (int j = 0; j < 18; j++) {
        int v = 18 + j * 3, w = 2 + j / 2;
        for (int dir = -1; dir <= 1; dir += 2)
            for (int d = 0; d <= w; d++) {
                int x = 26 + dir * d, y = v + d * 2 / 3 + sr_rnd(3);
                if (x < 17 || x > 32 || !sr_rnd(5)) continue;
                sr_dot(x, y, 0x414);
                sr_dot(x, y - 1, 0x413);
            }
    }
    for (int x = 0; x < 26; x++) {
        int h = 99 - x / 6 + sr_rnd(2);
        for (int y = h; y < 104; y++) sr_dot(x, y, (y == h) ? 0x415 : (y < h + 2 ? 0x414 : 0x412));
    }
    // Timber diagonal, pegs and snow under the brace.
    for (int x = 0; x < 48; x++) {
        int y = 139 + (x * 3) / 5;
        for (int j = 0; j < 10; j++) sr_dot(x, y + j, 0x3f0 + (int[]){15, 11, 12, 12, 13, 13, 14, 13, 15, 15}[j]);
        if (x < 7)
            for (int j = 127; j < 176; j++)
                if (x < sr_rnd(7)) sr_dot(x, j, AT(-1, j - x / 3));
    }
    for (int y = 130; y < 182; y++)
        for (int x = 18; x < 27; x++) {
            int p = (int[]){15, 13, 12, 11, 13, 13, 14, 14, 15}[x - 18];
            if (sr_rnd(8) == 0 && p < 15) p++;
            sr_dot(x, y, 0x3f0 + p);
        }
    for (int li = 0, y = 138; li < 3; li++, y = li == 1 ? 156 : 170) {
        sr_dot(22, y, 0x3fb);
        sr_dot(22, y + 1, 0x3ff);
    }
    for (int x = 0; x < 48; x++) {
        int drift = 176 + x / 7 - (x > 27 ? (x - 27) / 2 : 0);
        for (int y = drift; y < 272; y++) {
            int z = y - drift;
            int p = 0x401;
            if (z < 4)
                p = 0x3f0 + (int[]){5, 3, 2, 1}[z];
            else if (y >= 190) {
                int h = y - x / 3;
                if (h > 214) h = y - x / 2;
                if (h > 192 && h < 211) h += sr_min(x / 4, sr_rnd(4));
                p = AT(-1 - sr_rnd(4), sr_clamp(h, 182, 271));
                if (x > 17 && h > 211 && h < 226) p = 0x401 + (sr_rnd(6) == 0);
            }
            sr_dot(x, y, p);
        }
    }
}
if (i == 3) {
    // A corrugated eave continuing the roof pitch, then a recessed service door.
    for (int x = 0; x < 48; x++) {
        int fall = (x + 2) * 3 / 10;
        for (int y = 0; y < 272; y++) {
            int z = y - fall, p = 0;
            if (z >= 56 && z < 81) {
                p = 0x300 + (int[]){4, 5, 7, 7, 7, 7, 7, 6, 6, 6, 5, 5, 3, 2, 3, 3, 2, 3, 4, 5, 6, 6, 7, 8, 8}[z - 56];
                if (z > 58 && z < 77 && sr_rnd(6) == 0) p += sr_rnd(3) - 1;
                if (x == 3 || x == 28) p = z < 67 ? 0x306 : 0x304;
                if ((x == 4 || x == 29) && z < 71) p = 0x308;
            } else if (z >= 81 && y < 208) {
                int k = 8;
                if (x >= 5 && x <= 10) k = (int[]){7, 5, 6, 6, 7, 8}[x - 5];
                if (x >= 11 && x < 27) {
                    k = (y < 132 && x % 6 != 3) ? 7 : 8;
                    if (y > 100 && y < 122 && x % 6 != 3) k = (x + y) % 5 ? 6 : 7;
                    if (y == 99 || y == 123 || y == 154 || y == 163) k = 6;
                    if (y == 153 || y == 162) k = 5;
                    if (y > 166 && y < 201 && y % 4 == 0) k = 7;
                    if (y > 127 && y < 153 && abs((y - 128) * 15 / 25 - (x - 11)) < 2) k = 6;
                }
                if (x >= 27) k = (int[]){8, 5, 4, 4, 4, 4, 5, 7, 7, 8, 8, 7, 7, 7, 7, 8, 8, 7, 6, 6, 8}[x - 27];
                if (z < 86) k = sr_min(8, k + 2);
                if (x >= 28 && x <= 32 && y > 116 && sr_rnd(8) == 0) k++;
                if (x < 4 && y > 84) k = AT(-1, y) & 15;
                if (y > 95 && x > 4 && sr_rnd(9) == 0) k = sr_clamp(k + (sr_rnd(3) ? 1 : -1), 3, 8);
                if (y >= 166 && x >= 11 && x < 27 && (x == 15 || x == 24)) k = 6;
                if (x >= 34 && y > 118 && y % 11 == 0) k = 6;
                if (x >= 28 && x <= 32 && y % 19 == 0) k = 6;
                p = (y >= 160 ? 0x310 : 0x300) + k;
            } else if (y >= 208) {
                int u = y - (x + 1) / 4;
                if (u < 208)
                    p = 0x318;
                else if (u < 218)
                    p = 0x360 + (sr_rnd(4) ? 13 : 14);
                else if (u < 224)
                    p = 0x360 + 2 + sr_rnd(3);
                else if (u < 233)
                    p = 0x360 + ((x + u) % 2 ? 4 : 3);
                else if (u < 244)
                    p = 0x361;
                else
                    p = 0x360 + 1 + sr_rnd(3);
                if (u == 225 || u == 232 || u == 244) p = 0x364;
                if (u > 233 && (x + 2 * u) % 37 == 0) p = 0x362;
                if (u > 229 && abs(x - 25 - (y - 230) * 2) < 2) p = 0x364;
            }
            AT(x, y) = p;
        }
    }
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 11; x++) sr_dot(13 + x, 140 + y, 0x315 + (sr_rnd(5) ? 1 : 2));
    STROKE(0x314, {14, 140}, {22, 140});
    STROKE(0x315, {15, 142}, {18, 142});
    sr_dot(20, 142, 0x314);
    for (int y = 202; y < 211; y++)
        for (int x = 0; x < 48; x++)
            if (sr_rnd(11) < y - 201) sr_dot(x, y, 0x318);
    // Bracket bolts, downpipe and hazard markings.
    for (int y = 99; y < 204; y += 18) {
        STROKE(0x314, {5, y}, {9, y});
        sr_dot(7, y + 1, 0x318);
    }
    for (int y = 172; y < 205; y++)
        for (int x = 28; x <= 32; x++) sr_dot(x, y, ((x + y) / 5) % 2 ? 0x317 : 0x31b);
    for (int x = 0; x < 5; x++)
        for (int y = 207; y < 272; y++)
            if (x < sr_rnd(6)) sr_dot(x, y, AT(-1, y - x / 3));
}
if (i == 4) {
    // The outer pier has snapped down towards the surviving corner.
    for (int x = -48; x < 0; x++)
        for (int y = 0; y < 202; y++) AT(x, y) = y < 128 ? 0 : 0x26a;
    POLY(0x26a, {-48, 94}, {-42, 94}, {-42, 91}, {-35, 91}, {-35, 96}, {-30, 96}, {-29, 100}, {-20, 100}, {-18, 103},
        {-10, 103}, {-9, 107}, {-4, 109}, {0, 108}, {0, 145}, {-48, 145});
    for (int x = -48; x < 0; x++) {
        int y = 88;
        while (!AT(x, y)) y++;
        sr_dot(x, y, 0x265 + sr_rnd(4));
        sr_dot(x, y + 1, 0x267 + sr_rnd(3));
        if (x % 6) sr_dot(x, y + 2, 0x269);
        if (sr_rnd(3)) sr_dot(x, y + 4, 0x268 + sr_rnd(3));
    }
    STROKE(0x268, {-47, 103}, {-36, 105}, {-20, 106}, {-17, 107});
    STROKE(0x269, {-36, 105}, {-34, 120}, {-34, 131});
    STROKE(0x268, {-34, 107}, {-22, 116}, {-12, 128});
    STROKE(0x269, {-31, 111}, {-20, 121}, {-16, 127});
    STROKE(0x269, {-32, 129}, {-26, 123}, {-22, 119}, {-15, 113});
    STROKE(0x268, {-24, 120}, {-15, 112}, {-12, 111});
    POLY(0x269, {0, 110}, {-7, 114}, {-9, 131}, {-16, 139}, {0, 145});
    // Irregular overlapping slabs. Draw each chipped face with its own rim.
    sr_slab(-54, 128, 36, 10, 21);
    sr_slab(-26, 147, 31, -14, 20);
    sr_slab(-53, 143, 26, -7, 27);
    sr_slab(-32, 150, 36, 18, 30);
    sr_slab(-50, 157, 35, 14, 32);
    sr_slab(-23, 174, 27, 10, 18);
    sr_slab(-51, 180, 28, -10, 21);
    sr_slab(-38, 185, 25, 1, 14);
    sr_slab(-18, 186, 16, -8, 12);
    STROKE(0x269, {-41, 155}, {-35, 155}, {-37, 159}, {-33, 165}, {-35, 169});
    STROKE(0x265, {-35, 159}, {-32, 164});
    STROKE(0x269, {-21, 157}, {-17, 160}, {-19, 162}, {-15, 166}, {-13, 173});
    STROKE(0x268, {-3, 110}, {-9, 107}, {-12, 107}, {-13, 110}, {-14, 122});
    STROKE(0x26a, {-7, 113}, {-11, 116}, {-12, 124}, {-11, 132});
    STROKE(0x269, {-2, 129}, {-6, 131}, {-8, 127}, {-9, 123});
    for (int y = 134; y < 201; y++)
        for (int d = 0; d < 5; d++)
            if (d < 1 + sr_rnd(5)) AT(-1 - d, y) = AT(0, y + (d + 1) / 2);
    for (int x = -48; x < 0; x++)
        for (int y = 197; y < 202; y++)
            if (sr_rnd(3)) AT(x, y) = AT(3 + sr_rnd(18), y);
    // The streamed wall's vertical ring starts one tile above the map origin.
    for (int x = -48; x < 0; x++)
        for (int y = 319; y >= 0; y--) AT(x, y) = y >= 16 ? AT(x, y - 16) : 0;
}
