// The grove, painted over the pens of the map.
for (int x = -64; x < 0; x++)
    for (int y = 0; y < 280; y++) {
        sr_P c = 0;
        if (y > 85 + x / 5) c = (x + y) % 2 ? 0x13f : 0x13e;
        if (y > 114 + x / 5) c = 0x13e;
        if (y >= 128) c = 0x137;
        if (y >= 136) c = AT(sr_rnd(8), y);
        if (y >= 168) c = AT(x + 176, y);
        if (y >= 183) c = AT(x + 200, y);
        if (y >= 217) c = AT(x + 192, y);
        sr_dot(x, y, c);
    }
// A gap of blue sky above a distant trunk, and hazy tree crowns with a notch of sky behind the liana.
for (int x = -64; x < 0; x++) {
    int y0 = 102 + (int)(4 * cos(x * .25)) + sr_min(11, abs(x + 25) / 2) + sr_rnd(4);
    for (int y = y0; y < 132; y++) {
        int tone = sr_min(12, 8 + (y - y0) / 5 + sr_rnd(2));
        sr_dot(x, y, 0x1e0 + tone);
    }
}
for (int x = -61; x < -13; x++) {
    int h = 96 + (int)(4 * sin(x * .39)) + sr_min(22, abs(x + 33) * 2) + sr_rnd(3);
    for (int j = 0; j < 9; j++) sr_dot(x, h + j, j < 3 ? 0x1e5 : 0x1e8 + sr_rnd(2));
}
// Tree fork and broken canopy.
POLY(0x137, {-64, 0}, {0, 0}, {0, 45}, {-4, 45}, {-12, 37}, {-24, 33}, {-32, 42}, {-39, 43}, {-45, 33}, {-64, 35});
POLY(0x137, {-64, 17}, {-51, 18}, {-39, 46}, {-38, 59}, {-32, 73}, {-24, 81}, {-34, 78}, {-49, 65}, {-60, 46},
    {-64, 45});
POLY(0x137, {0, 49}, {0, 71}, {-7, 62}, {-14, 57}, {-18, 46}, {-28, 38}, {-25, 34}, {-13, 43}, {-8, 54}, {-4, 57});
STROKE(0x131, {-24, 38}, {-15, 45}, {-11, 54}, {-7, 58}, {-3, 59}, {0, 55});
STROKE(0x132, {-18, 46}, {-14, 56}, {-7, 63}, {-2, 69});
for (int i = 0; i < 86; i++) sr_sprig(-64 + sr_rnd(63), sr_rnd(8) + 11, sr_rnd(2) ? 1 : -1);
// Dappled light and a few narrow falling leaf sprays.
for (int i = 0; i < 15; i++) {
    int u = -48 + sr_rnd(43), v = 21 + sr_rnd(14);
    if (AT(u, v) == 0x137) sr_sprig(u, v, -1);
}
for (int i = 0; i < 7; i++) {
    int x = -48 + i * 2, y = 46 + i * 3;
    STROKE(0x131, {x, y}, {x + 5, y + 8}, {x + 8, y + 9});
    if (i % 2) sr_sprig(x + 4, y + 6, 1);
}
for (int i = 0; i < 6; i++) {
    int x = -47 + i * 2, y = 67 + i * 2;
    STROKE(0x131, {x, y}, {x + 1, y + 6}, {x + 6, y + 14});
    STROKE(0x132, {x + 1, y + 7}, {x + 4, y + 13});
}
STROKE(0x131, {-24, 36}, {-23, 40}, {-17, 49}, {-15, 52});
STROKE(0x132, {-13, 43}, {-11, 46}, {-8, 52});
STROKE(0x131, {-2, 52}, {-5, 47}, {-6, 41}, {-9, 37});
// Long liana, sagging between the two limbs.
STROKE(0x131, {-45, 48}, {-39, 57}, {-34, 61}, {-26, 64}, {-21, 64}, {-14, 60}, {-12, 58});
STROKE(0x132, {-36, 60}, {-30, 64}, {-23, 65}, {-18, 64});
STROKE(0x131, {-32, 63}, {-32, 76}, {-29, 83}, {-20, 87}, {-14, 88}, {-9, 87}, {-3, 81}, {0, 83});
STROKE(0x132, {-31, 71}, {-31, 76}, {-28, 82}, {-19, 86});
STROKE(0x131, {-13, 88}, {-13, 98}, {-11, 104}, {-11, 109});
STROKE(0x131, {-20, 64}, {-20, 69}, {-21, 72});
{
    static const sr_Pt list[] = {{-32, 63}, {-16, 62}, {-29, 81}, {-14, 87}, {-8, 85}, {-4, 62}, {-21, 33}};
    for (int li = 0; li < (int)(sizeof list / sizeof *list); li++) {
        const sr_Pt p = list[li];
        sr_sprig(p.x, p.y, 1);
    }
}
STROKE(0x131, {-7, 85}, {-5, 87}, {-1, 88}, {0, 92});
STROKE(0x131, {-10, 87}, {-9, 92}, {-5, 97}, {-2, 99}, {0, 98});
STROKE(0x132, {-15, 85}, {-13, 80}, {-14, 70}, {-12, 59});
STROKE(0x131, {-22, 42}, {-22, 54}, {-18, 63}, {-18, 68});
STROKE(0x132, {-33, 81}, {-32, 92}, {-29, 100});
for (int k = 0; k < 6; k++) {
    sr_sprig(-35 + k, 88 + k * 3, 1);
    sr_sprig(-62 + k, 89 + k * 2, -1);
}
// Broad rolling shrub line.
for (int x = -64; x < 0; x++) {
    int h = 125 - (int)(12 * exp(-pow((x + 29) / 13., 2))) - sr_rnd(4);
    for (int y = h; y < 136; y++) sr_dot(x, y, 0x137);
    if (sr_rnd(2)) sr_sprig(x, h + sr_rnd(9), sr_rnd(2) ? 1 : -1);
}
for (int i = 0; i < 22; i++) sr_sprig(-64 + sr_rnd(64), 128 + sr_rnd(7), -1);
// Low mound leading into the original soil.
for (int x = -64; x < 0; x++) {
    int top = 167 - (int)(10 * exp(-pow((x + 40) / 18., 2))) - sr_rnd(2);
    for (int y = top; y < 184; y++) {
        int h = y - top;
        sr_dot(x, y, h < 2 ? 0x1a5 + sr_rnd(2) : h < 8 ? 0x1a6 : (sr_rnd(2) ? 0x1ac : 0x1a6));
    }
}
for (int j = 0; j < 45; j++) {
    int x = -64 + sr_rnd(52);
    int y = 164 + sr_rnd(9) - (int)(8 * exp(-pow((x + 40) / 16., 2)));
    STROKE(0x1a5, {x, y}, {x - 3, y - 3}, {x - 6, y - 4});
    STROKE(0x1a4, {x - 3, y - 4}, {x - 5, y - 5});
}
// Pinpoint highlights on the scrub. Stone joint recedes with the bevel.
{
    static const sr_Pt list[] = {
        {-32, 117}, {-28, 115}, {-37, 119}, {-24, 119}, {-21, 122}, {-17, 124}, {-12, 127}, {-6, 125}};
    for (int li = 0; li < (int)(sizeof list / sizeof *list); li++) {
        const sr_Pt p = list[li];
        sr_sprig(p.x, p.y, -1);
        sr_sprig(p.x + 2, p.y + 1, 1);
        sr_dot(p.x, p.y - 1, 0x134);
    }
}
for (int x = -17; x < -3; x++) {
    int y = 167 + (x + 6) / 5 + sr_rnd(2);
    sr_dot(x, y, 0x1ab);
    sr_dot(x, y + 1, 0x1a5);
    sr_dot(x, y + 2, 0x1a6);
}
for (int y = 217; y < 252; y++)
    for (int x = -15; x < 0; x++) {
        int u = x + 192;
        if (x < -2 && x > -11 && y >= 221) u += sr_min(4, (y - 221) / 5);
        sr_dot(x, y, AT(u, y));
    }
// Continue the root to a fine tip at the chipped paving.
for (int x = -15; x < 0; x++)
    for (int y = 163; y < 183; y++) {
        if (y <= 168 + x / 3)
            sr_dot(x, y, AT((x + 18) % 6, y - x / 7));
        else if (y <= 176)
            sr_dot(x, y, sr_rnd(8) < y - 169 ? 0x1ac : 0x1a6);
        else
            sr_dot(x, y, AT(1 + sr_rnd(10), y));
    }
for (int x = -38; x < 0; x++) {
    int u = -x;
    int top = 209 - sr_max(0, (u - 6) / 5) + (u > 25 ? (u - 25) / 3 : 0);
    int height = sr_max(1, 9 - u / 4);
    for (int j = 0; j < height; j++) {
        int shade = j == 0 ? 7 : j == 1 ? 11 : j == 2 ? 10 : j == 3 ? 12 : j < height - 1 ? 6 : 7;
        if (j == 1 && u < 9) shade = 10;
        if (j >= 1 && j < 4 && sr_rnd(4) == 0 && shade < 12) shade += 1;
        if (j == 2 && u < 7) shade = 11;
        if (j == 4 && u < 6) shade = 12;
        sr_dot(x, top + j, 0x100 + shade);
    }
}

// Thin boundary details where the vines wrap behind the tree.
STROKE(0x131, {-5, 44}, {-1, 47}, {-1, 49});
STROKE(0x132, {-4, 81}, {-2, 83}, {-1, 86}, {-1, 89}, {0, 92});
STROKE(0x131, {-6, 91}, {-3, 92}, {-1, 95});
STROKE(0x132, {-3, 92}, {-1, 92}, {0, 93});
sr_dot(-1, 82, 0);
sr_dot(-1, 99, 0x13f);
sr_dot(-1, 70, 0);
for (int x = -5; x < 0; x++)
    for (int y = 121; y <= 126 + x / 2; y++) sr_dot(x, y, ((x + y) & 1) ? 0x13e : 0x13f);
sr_dot(-4, 125, 0x132);
sr_dot(-3, 123, 0x132);
for (int x = -4; x < 0; x++)
    for (int y = 163; y <= 166; y++) sr_dot(x, y, AT(2 + x % 3, y));
// The left bevel of the slab supporting the root.
for (int x = -7; x < 0; x++) {
    int dy = (-x - 1) / 2;
    for (int y = 222; y < 235; y++) {
        int k = y - 222 - dy;
        int p = k < 0 ? 7
            : k == 0  ? (x < -4 ? 11 : 2)
            : k < 3   ? 10 + sr_rnd(2)
            : k < 7   ? 3 + sr_rnd(2)
            : k < 9   ? 12
                      : 6;
        if (-x >= 6) p = k == 1 ? 11 : k >= 2 ? 6 : 7;
        sr_dot(x, y, 0x100 + p);
    }
}
STROKE(0x109, {-3, 224}, {-1, 224});
STROKE(0x102, {-3, 228}, {-1, 228});
STROKE(0x104, {-4, 230}, {-2, 230}, {0, 230});
STROKE(0x103, {-4, 239}, {-1, 237});
STROKE(0x10a, {-3, 239}, {-1, 238});
sr_dot(-1, 239, 0x104);
