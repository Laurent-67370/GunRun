// The same as in Metal Slug X: both games have the same tomb map, cell by cell.
// Tower extensions on live layers. The front face ornaments use the corresponding complete friezes elsewhere in this
// same stage map.
static int tower_steps(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    int x = u, v = y;
    if (p->m.map != 0x22faf0)
        return 0;
    else if (u >= 944 && u < 984 && y >= 1312 && y < 1570) {
        if (y < 1398) {
            x -= 64;
            v += 48;
        } else if (y < 1432) {
            x -= 64;
            v += 96;
        } else if (y < 1448)
            x -= 56;
        else if (y < 1472) {
            x -= 608;
            v -= 544;
        } else if (y < 1498) {
            x -= 64;
            v -= 96;
        } else if (y < 1528) {
            x -= 608;
            v -= 592;
        } else if (y < 1570 - (u - 944) / 3)
            x = 912 + ((u - 944) & 31);
        else
            return 1;
    } else if (u >= 720 && u < 760 && y >= 1741 && y < 1968) {
        if (y < 1808)
            x = 688 + ((u - 720) & 31);
        else if (y < 1845) {
            x -= 316;
            v -= 44;
        } else if (u >= 730) {
            x -= 62;
            if (y >= 1960) return 0;
        } else
            return 0;
    } else if (u >= 704 && u < 744 && y >= 1973 && y < 2160) {
        if (y < 1992)
            x = 632 + ((u - 704) & 15);
        else if (y < 2008)
            x = 644 + ((u - 704) & 31);
        else if (y < 2037) {
            x -= 156;
            v -= 236;
        } else if (y >= 2081 + (u - 704) / 4) {
            int d = u - 704;
            x = 688 + ((d + 9) & 15);
            v = y - d / 4;
        } else
            return 0;
    } else if (u >= 120 && u < 160 && y >= 1685 && y < 1920) {
        if (y < 1712) {
            x = 160 + ((u - 160) & 15);
            v = y - (160 - u) / 6;
        } else if (y < 1724) {
            x += 508;
            v += 284;
        } else if (y < 1748) {
            x += 259;
            v += 52;
        } else if (y < 1776)
            x += 128;
        else if (y < 1800) {
            x += 159;
            v -= 868;
        } else if (u >= 144 && y < 1848)
            x = 160 + ((u - 144) & 15);
        else
            return 0;
    } else if (u >= 168 && u < 208 && y >= 1232 && y < 1384) {
        if (y < 1320) {
            int d = 208 - u;
            if (d > 9) return 1;
            int z = (y - 1232) % 48;
            if (z < 8 && d > 2 + z) return 1;
            if (z >= 16 && d > 24 - z) return 1;
            x = 208 + (d % 6);
            v = y + (d + 3) / 4;
        } else if (y < 1352)
            x += u < 176 ? 64 : 32;
        else {
            x += 64;
            v -= 141;
        }
    } else if (u >= 88 && u < 128 && y >= 869 && y < 936) {
        if (y < 908)
            x += 384;
        else {
            x += 419;
            v += 4;
        }
    } else
        return 0;
    unsigned c = temple_tex(p->m.map, p->m.height, x, v);
    if (c) *pixel = s_pens[s_pal_bank][c];
    return 1;
}
