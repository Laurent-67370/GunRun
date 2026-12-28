// Inert scenery in the added strips (3, 4 and 5, Extended with the full width only): it stands there, to the left as to
// the right, from the moment its place comes into the wide picture, as its first pose, until the object itself is on the
// list shown; and what the game takes away at the old edge stays where it is until it is out of the wide picture
// (leavers.inc, Obj::inert). Drawing only: no object is made, no slot, time or place changes. Only what no shot meets
// and what does nothing but stand there: the game's stands.h has the list, made and checked by a tool.
// Included by leavers.inc: it uses its sets, their layers and the picture halfway.
namespace stands {
// Of one area, in the order of cam: the camera's place at which the game makes it; x, y: its place in the level (of its
// layer, layers[]); pose: its first drawing in the cartridge, 0: only kept when it leaves; colours: the palette's number
struct Row {
    uint16_t cam;
    int16_t x, y;
    uint32_t pose;
    uint16_t colours;
    uint8_t layer;
    bool turned;
};

struct Area {
    uint8_t mission, part;
    uint16_t first, count;
};
} // namespace stands
#include LEAVERS_STANDS

namespace stands {
constexpr int kReach = 120; // dots beside the wide picture from which on a place counts
constexpr int kAhead = 560; // how far ahead of the camera a row can stand in the wide picture
constexpr int kSlack = 8;

struct State {
    uint64_t drawn; // The step its object first drew itself
    Set *set;
    bool over;
};

inline thread_local State state[std::size(rows)];
inline thread_local int first, next, last; // rows of this area; before next all are over
inline thread_local uint16_t area = 0xffff;
inline thread_local int camera; // of the picture shown last

inline void drop(State &s) {
    if (s.set) *s.set = Set{}, s.set = nullptr;
}

inline void forget() {
    for (int i = first; i < last; i++) drop(state[i]), state[i] = State{};
    first = next = last = 0;
    area = 0xffff;
}

// An object draws itself for the first time: is it one of them? Only once the camera has come to its place in the list; a
// few dots off, as some are placed from where the camera is at that moment
inline bool made(int x, int y) {
    for (int i = first; i < last; i++)
        if (!state[i].drawn && rows[i].cam <= camera + kSlack && std::abs(rows[i].x - x) <= kSlack &&
            std::abs(rows[i].y - y) <= kSlack) {
            state[i].drawn = tick;
            return true;
        }
    return false;
}

// Once a picture; pad: how wide a strip is
inline void picture(const NeoGeo &b, int pad) {
    const uint8_t *ram = b.ram.data();
    if (const uint16_t now = uint16_t(ram[kMission] << 8 | ram[kPart]); now != area) {
        forget();
        area = now;
        for (const auto &one : areas)
            if (one.mission == now >> 8 && one.part == (now & 255)) first = next = one.first, last = first + one.count;
    }
    camera = int(w(ram, kCamera));
    int low = 0;
    for (int i = next; i < last && rows[i].cam <= camera + kAhead; i++) {
        const auto &row = rows[i];
        auto &s = state[i];
        int32_t X, Y;
        // Passed without having stood here (a loaded game), its object on the list shown, or out of the picture
        if (!s.set && (camera >= row.cam || s.drawn)) s.over = true;
        if (s.set && s.drawn && step() >= s.drawn) drop(s), s.over = true;
        if (s.over && i == next) next++;
        if (s.over || !row.pose || !layerAt(layers[row.layer], tick, X, Y)) continue;
        const int x = row.x + (X >> 16);
        // (the chip counts lines round every 512: what is a screen above or below is not in the picture)
        if (x < -pad - kReach || x > 320 + pad + kReach || std::abs(row.y + (Y >> 16) - 384) > 250) {
            s.over = camera >= row.cam;
            drop(s);
            continue;
        }
        if (s.set && !(s.set->pals ? colours(b, row, s.set->rgb[0]) : coloured(ram, s.set->c[0].attr >> 8, row.colours)))
            drop(s);
        if (!s.set) {
            int slot = 0;
            while (slot < 256 && !coloured(ram, slot, row.colours)) slot++;
            for (int k = kKept; k < kKept + kStands && !s.set; k++)
                if (!sets[k].left) s.set = &sets[k];
            if (!s.set) continue;
            Set &set = *s.set;
            set = Set{};
            // Nothing before it had these colours: the cartridge's own
            if (slot == 256) {
                slot = 0;
                if (!colours(b, row, set.rgb[0])) {
                    s.set = nullptr;
                    continue;
                }
                set.pals = 1;
            }
            set.obj = -1;
            set.left = set.stands = true;
            set.layer = layers[row.layer];
            set.tick = tick;
            while (!layerNow(set.layer, set.tick)) set.tick--;
            columns(b, set, row, x, row.y + (Y >> 16), slot);
        }
        // The game's own things stand over them: the lowest place of its list
        if (!low) {
            low = 381;
            for (uint64_t k = preclip::total; k-- > 0 && preclip::total - k <= preclip::kRing;) {
                const auto &c = preclip::ring[k % preclip::kRing];
                if (c.frame + 4 < b.frame) break;
                if (!c.down && c.slot < low) low = c.slot;
            }
        }
        for (int k = 0; k < s.set->n; k++) s.set->c[k].prio = low;
    }
}
} // namespace stands
