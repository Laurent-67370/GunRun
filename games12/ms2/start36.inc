// Camera origin extensions, in the corresponding ROM map's coordinate system. Sample map data, never the composite
// screen, so actors and shadows cannot burn into a side band.
static int start36(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    if (u >= 0 || u < -48) return 0;
    int x, d = -u - 1;
    switch (p->m.map) {
    case 0x2425d8:
        // Carry the bank down behind the deck. The rail bed follows a 128-pixel repeat, separate from the 192-pixel
        // car pitch.
        if (y < 208) return 1;
        if (y < 229) {
            if (y < 223 + d / 8) return 1;
            x = (d * 5 / 7) % 13;
            y -= ((x + d) * 2) / 11;
        } else
            x = u + (y < 272 ? 192 : 256);
        break;
    case 0x23af10:
        x = u + 192;
        break;
    case 0x26caf4:
        // Continue the snow crest without copying the fence. Fade its incline into the horizontal packed snow just
        // above the hull.
        if (y < 288) return 1;
        if (y < 352) {
            x = d * 4 / 5;
            if (y < 314 - d / 6) return 1;
            if (y < 340) y += ((x + d) * 2 / 10) * (340 - y) / 26;
        } else if (y < 402) {
            // The next road wheel and its ice lip sit two pixels lower.
            x = u + 64;
            y += 2;
        } else
            x = u + 65;
        break;
    case 0x2736f4:
        // Keep the animated water at its original height.
        x = u + (y < 16 ? 65 : 48);
        break;
    default:
        return 0;
    }
    int pal = temple_tex(p->m.map, p->m.height, x, y);
    if (pal) *pixel = s_pens[s_pal_bank][pal];
    return 1;
}
