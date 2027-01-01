// Which translated blocks a tool of slug_nc.cpp looks into (included by the three exec.c, after lookup()). A block runs
// as a whole, so one with such a place in it is interpreted while the tool is on. All the others can run as they are:
// interpreting everything made a Boss Rush up to a tenth slower on the whole.
extern int slug_hooking;
extern int slug_hook_count;
extern uint8_t slug_hook_map[];
extern int slug_hook(uint32_t pc);

// Most of the places are an entry of their block, and the table of entries says which block that is. The others have to
// be listed here with an entry of theirs, because blocks can lie inside one another: the entry before a place may be
// another block's. tests/test_hooked/hooked_test.py compares the list with the translated program.
static const struct { uint32_t place, entry; } kInside[] = {
#if SLUG_GAME == SLUG_MS1
    {0x028618, 0x02856E}, {0x0437F0, 0x0436DE}, {0x0969FE, 0x0969CA}, {0x045984, 0x04593A}, {0x00200C, 0x001F84},
#elif SLUG_GAME == SLUG_MS2
    {0x08EB16, 0x08EB12}, {0x092D9C, 0x092D60}, {0x09078A, 0x090708}, {0x0907A8, 0x090724},
    {0x090876, 0x090840}, {0x09B462, 0x09B42C}, {0x07A4B8, 0x07A480}, {0x0739E0, 0x0739A8},
    {0x0739AE, 0x0739A8},
#elif SLUG_GAME == SLUG_MSX
    {0x016B9E, 0x016744}, {0x08C0E6, 0x08C0C2}, {0x0C7CB0, 0x0C7CA6}, {0x01A10A, 0x01A0D4},
    {0x0C84BE, 0x0C8442}, {0x0657CE, 0x065666},
#endif
    {0, 0},
};

static uint8_t s_hooked[0x80000]; // one for each word of the fixed program
static int s_hooked_count;
static int s_hooked_unknown; // a place is in neither table: everything is interpreted, so that it isn't missed

static ng_func_t block_of(uint32_t place) {
    ng_func_t block = s_tab_fixed[place >> 1];
    for (size_t i = 0; !block && kInside[i].place; i++)
        if (kInside[i].place == place) block = s_tab_fixed[kInside[i].entry >> 1];
    return block;
}

static void find_hooked(void) {
    memset(s_hooked, 0, sizeof(s_hooked));
    s_hooked_unknown = 0;
    for (uint32_t word = 0; word < 0x80000; word++) {
        if (!(slug_hook_map[word >> 3] >> (word & 7) & 1)) continue;
        const ng_func_t block = block_of(word << 1);
        if (!block) s_hooked_unknown = 1;
        for (uint32_t other = 0; block && other < 0x80000; other++)
            if (s_tab_fixed[other] == block) s_hooked[other] = 1;
    }
    s_hooked_count = slug_hook_count;
}

// 1: the translated program can go on here, although a tool is on.
static inline int runs_translated(uint32_t pc) {
    if (s_interp_only || !lookup(pc)) return 0;
    if (s_hooked_count != slug_hook_count) find_hooked();
    pc &= 0xFFFFFF;
    return !s_hooked_unknown && (pc >= 0x100000 || !s_hooked[pc >> 1]);
}

// 1: it went on from another place.
static inline int slug_hooked(void) {
    const uint32_t pc = m68k_get_reg(NULL, M68K_REG_PC) & 0xFFFFFF;
    return pc < 0x100000 && (slug_hook_map[pc >> 4] >> (pc >> 1 & 7) & 1) && slug_hook(pc);
}
