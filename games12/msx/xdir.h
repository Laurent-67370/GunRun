// NGH-250 map metadata only. Host pointers use canonical big-endian bytes. Call once per layer per frame. A result
// describes a candidate submitted to the renderer; verify against the live sprite ring before drawing.
#ifndef MS2_DIRECTORY_H
#define MS2_DIRECTORY_H
#include <stdint.h>
#include <stddef.h>

typedef struct {
    unsigned layer, ring, descriptor, map, companion, width, height;
    int base_column, bottom_row, top_row;
    int scroll_x, scroll_y, previous_x, previous_y;
    int scale_x, scale_y;
    unsigned ranges;
} MS2MapInfo;

static inline unsigned ms2_dir16(const uint8_t *p) { return ((unsigned)p[0] << 8) | p[1]; }

static inline unsigned ms2_dir32(const uint8_t *p) { return ms2_dir16(p) * 65536u + ms2_dir16(p + 2); }

static inline int ms2_dir_signed(const uint8_t *p) { return (int)(ms2_dir16(p) ^ 32768u) - 32768; }

// Index order is logical, not the draw order. Sort by ring if needed. Inputs must be a 5MiB P image and a contiguous
// 64KiB RAM image.
static inline int ms2_map_info(const uint8_t *rom, const uint8_t *ram, unsigned index, MS2MapInfo *out) {
    static const unsigned layers[4] = {0xc72e, 0xd7b6, 0xe83e, 0xe8c6};
    if (!rom || !ram || !out || index >= 4) return 0;
    const uint8_t *s = ram + layers[index];
    unsigned desc = ms2_dir32(s + 0x2e);
    unsigned ring = ms2_dir16(s + 0x2c) + 1;
    if (!desc || (desc & 1) || desc > 0x100000 - 12 || ring + 31 >= 381) return 0;
    const uint8_t *m = rom + desc;
    unsigned addr = ms2_dir32(m), w = ms2_dir16(m + 8), h = ms2_dir16(m + 10);
    if (addr < 0x300000 || addr >= 0x500000 || (addr & 1) || !w || w > 1024 || !h || h > 256 ||
        w * h * 4u > 0x500000u - addr)
        return 0;
    out->layer = layers[index];
    out->ring = ring;
    out->descriptor = desc;
    out->map = addr;
    out->companion = ms2_dir32(m + 4);
    out->width = w;
    out->height = h;
    out->base_column = ms2_dir_signed(s + 0x32);
    out->bottom_row = ms2_dir_signed(s + 0x34);
    out->top_row = out->bottom_row + 1 - (int)h;
    out->scroll_x = ms2_dir_signed(s);
    out->scroll_y = ms2_dir_signed(s + 4);
    out->previous_x = ms2_dir_signed(s + 0x1c);
    out->previous_y = ms2_dir_signed(s + 0x20);
    out->scale_x = ms2_dir_signed(s + 0x26);
    out->scale_y = ms2_dir_signed(s + 0x28);
    out->ranges = ms2_dir32(s + 0x3e);
    return 1;
}

// No wrapping or repetition is implied. Read a column-major world cell only after the plane and world coordinate have
// been independently fit.
static inline int ms2_map_cell(
    const uint8_t *rom, const MS2MapInfo *p, int col, int row, unsigned *tile, unsigned *attr) {
    unsigned x = (unsigned)col - (unsigned)p->base_column;
    unsigned y = (unsigned)row - (unsigned)p->top_row;
    if (x >= p->width || y >= p->height) return 0;
    const uint8_t *cell = rom + p->map + 4 * (x * p->height + y);
    *tile = ms2_dir16(cell);
    *attr = ms2_dir16(cell + 2);
    return 1;
}
#endif
