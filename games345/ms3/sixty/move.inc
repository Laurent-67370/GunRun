// Which way everything went from the picture before to this one, and this one taken half of it back.
static int d9(int a, int b) { return ((a - b + 256) & 511) - 256; }

// Never past the middle; the odd pixel goes to the later picture
static int halfof(int v) { return v >= 0 ? v / 2 : -((1 - v) / 2); }

struct Item {
    uint32_t obj;
    int order, x, y;
    std::vector<const preclip::Column *> c;
    int dx = 0, dy = 0, known = 0;
};

static std::string why;

// The drawings a picture shows, in the order the game made them; owner: which of them each slot belongs to
static void items(const Kept &kept, std::vector<Item> &out, int *owner, int &lost) {
    struct Got {
        uint64_t order;
        int slot;
        const preclip::Column *c;
        const Drawing *d;
    };

    std::vector<Got> got;
    bool have[381] = {};
    std::fill_n(owner, 381, -1);
    out.clear();
    lost = 0;
    for (uint64_t i = kept.midTotal; i-- > 0 && kept.midTotal - i <= 2048;) {
        const auto &c = preclip::ring[i & 8191];
        if (c.frame + 8 < kept.frame) break;
        if (c.slot < 1 || c.slot >= 381 || have[c.slot] || c.clipped) continue;
        if ((kept.mid[1][c.slot] >> 7) != (c.x & 511) || kept.mid[0][c.slot] != (((-c.y & 511) << 7) | c.h)) continue;
        have[c.slot] = true;
        got.push_back({of[i & 8191].order, c.slot, &c, &of[i & 8191]});
    }
    std::sort(got.begin(), got.end(),
        [](const Got &a, const Got &b) { return a.order != b.order ? a.order < b.order : a.slot < b.slot; });
    for (size_t i = 0; i < got.size(); i++) {
        if (!i || got[i].order != got[i - 1].order) {
            Item t{got[i].d->obj, 0, got[i].d->x, got[i].d->y, {}};
            for (const auto &o : out) t.order += o.obj == t.obj;
            out.push_back(std::move(t));
        }
        out.back().c.push_back(got[i].c);
        owner[got[i].slot] = int(out.size()) - 1;
    }
}

static bool alike(const preclip::Column &a, const preclip::Column &b) {
    return a.h == b.h && a.attr == b.attr && !std::memcmp(a.tiles, b.tiles, 2 * a.h);
}

// The way most like columns of two drawings went, near (x, y)
static bool agree(const Item &a, const Item &b, int x, int y, int &ox, int &oy) {
    int best = 0, bx = 0, by = 0, far = 0;
    for (const auto *p : a.c)
        for (const auto *q : b.c)
            if (alike(*p, *q)) {
                const int u = p->x - q->x, v = d9(p->y, q->y);
                if (std::abs(u - x) > 48 || std::abs(v + y) > 48) continue;
                int n = 0;
                for (const auto *r : a.c)
                    for (const auto *s : b.c) n += alike(*r, *s) && r->x - s->x == u && d9(r->y, s->y) == v;
                const int f = std::abs(u - x) + std::abs(v + y);
                if (n > best || (n == best && f < far)) {
                    best = n;
                    bx = u;
                    by = -v;
                    far = f;
                }
            }
    if (!best) return false;
    ox = bx;
    oy = by;
    return true;
}

// Columns of no object that stand in another slot than in the picture before (some routines fill two halves of the list
// in turn). The same column near by, only if there is exactly one it can be. One with a row more or less than before
// comes out of something or goes into it: its edge stands still while it moves, half of that would be wrong, so it
// stays unknown (grows)
struct Lone {
    const Kept &o, &k;
    const int *ownA, *ownB;
    const bool *layer;
    int *fx, *fy;
    bool used[381] = {}, done[381] = {}, open[381] = {}, grows[381] = {};
};

static int rowsof(const Kept &kept, int s) { return std::min(32, kept.mid[0][s] & 63); }

static bool lone(const Kept &kept, const int *own, const bool *layer, int s) {
    return s > 0 && s < 381 && own[s] < 0 && !layer[s] && (kept.mid[0][s] & 63) && !(kept.mid[0][s] & 64);
}

static bool same60(Lone &l, int s) {
    const Kept &o = l.o, &k = l.k;
    const int h = rowsof(k, s);
    for (int pass = 0; pass < 2; pass++) {
        int found = 0, x = 0, y = 0, at = 0;
        for (int q = 1; q < 381; q++) {
            if (!lone(o, l.ownA, l.layer, q)) continue;
            const int g = rowsof(o, q), u = d9(k.mid[1][s] >> 7, o.mid[1][q] >> 7);
            if (std::abs(u) > 32 || (pass ? std::abs(g - h) != 1 : g != h)) continue;
            for (int up = pass ? -1 : 0; up <= (pass ? 1 : 0); up++) { // row i now is row i+up before
                const int a = std::max(0, -up), b = std::min(h, g - up);
                if (b - a < std::min(g, h) ||
                    std::memcmp(&k.tiles[64 * s + 2 * a], &o.tiles[64 * q + 2 * (a + up)], 4 * (b - a)))
                    continue;
                const int v = d9(k.mid[0][s] >> 7, o.mid[0][q] >> 7) + 16 * up;
                if (std::abs(v) > 32 || (found && u == x && v == y)) continue;
                if (pass) {
                    l.grows[s] = true;
                    return false;
                }
                if (found++) return false;
                x = u;
                y = v;
                at = q;
            }
        }
        if (found) {
            l.fx[s] = x;
            l.fy[s] = y;
            l.used[at] = l.done[s] = true;
            return true;
        }
    }
    return false;
}

// What is left: beside a column of the same thing (next slot, next to it, same colours) as that one; or a whole group
// whose drawing changed, as its middle went, if there is one such group before and now
static bool beside(const Kept &kept, int a, int b) {
    return (kept.tiles[64 * a + 1] >> 8) == (kept.tiles[64 * b + 1] >> 8) &&
        std::abs(d9(kept.mid[1][a] >> 7, kept.mid[1][b] >> 7)) <= 16;
}

// columns side by side of one thing: one way for all of it, or a pixel opens between them
static void whole60(Lone &l) {
    auto in = [&](int s) { return lone(l.k, l.ownB, l.layer, s) && !l.open[s]; };
    for (int s = 1; s < 381; s++)
        if (in(s)) {
            int e = s + 1;
            while (e < 381 && in(e) && beside(l.k, e - 1, e) && std::abs(l.fx[e] - l.fx[e - 1]) <= 2 &&
                std::abs(l.fy[e] - l.fy[e - 1]) <= 2)
                e++;
            const int m = (s + e - 1) / 2;
            for (int i = s; i < e; i++)
                if (std::abs(l.fx[i] - l.fx[m]) <= 3 && std::abs(l.fy[i] - l.fy[m]) <= 3) {
                    l.fx[i] = l.fx[m];
                    l.fy[i] = l.fy[m];
                }
            s = e - 1;
        }
}

struct Group {
    int first, n, pal, x, y;
};

static int rest60(Lone &l) {
    for (int turn = 0; turn < 2; turn++)
        for (int i = 2; i < 381; i++) {
            const int s = turn ? 382 - i : i, p = turn ? s + 1 : s - 1;
            if (s < 1 || s > 380 || p > 380) continue;
            if (l.open[s] && !l.grows[s] && l.done[p] && beside(l.k, s, p)) {
                l.fx[s] = l.fx[p];
                l.fy[s] = l.fy[p];
                l.open[s] = false;
                l.done[s] = true;
            }
        }
    auto groups = [&](const Kept &q, auto in) {
        std::vector<Group> z;
        for (int s = 1; s < 381; s++)
            if (in(s)) {
                int e = s + 1;
                while (e < 381 && in(e) && beside(q, e - 1, e)) e++;
                const int x0 = (q.mid[1][s] >> 7);
                int a = 99, b = -99, c = 999, d = -999;
                for (int i = s; i < e; i++) {
                    const int x = d9(q.mid[1][i] >> 7, x0), y = d9(512 - (q.mid[0][i] >> 7), 128) + 128;
                    a = std::min(a, x);
                    b = std::max(b, x + 16);
                    c = std::min(c, y);
                    d = std::max(d, y + 16 * rowsof(q, i));
                }
                z.push_back({s, e - s, q.tiles[64 * s + 1] >> 8, x0 + (a + b) / 2, (c + d) / 2});
                s = e - 1;
            }
        return z;
    };
    int left = 0;
    for (int s = 1; s < 381; s++) left += l.open[s];
    if (!left) return 0;
    const auto A = groups(l.o, [&](int s) { return lone(l.o, l.ownA, l.layer, s) && !l.used[s]; }),
               B = groups(l.k, [&](int s) { return l.open[s] && !l.grows[s]; });
    for (const auto &g : B) {
        const Group *b = nullptr;
        int near = 0, mine = 0;
        for (const auto &q : A)
            if (q.pal == g.pal && std::abs(d9(g.x, q.x)) <= 48 && std::abs(g.y - q.y) <= 48) {
                near++;
                b = &q;
            }
        for (const auto &q : B) mine += q.pal == g.pal && std::abs(d9(g.x, q.x)) <= 48 && std::abs(g.y - q.y) <= 48;
        if (near != 1 || mine != 1 || b->n != g.n || std::abs(d9(g.x, b->x)) > 12 || std::abs(g.y - b->y) > 12)
            continue;
        for (int s = g.first; s < g.first + g.n; s++) {
            l.fx[s] = d9(g.x, b->x);
            l.fy[s] = b->y - g.y;
            l.open[s] = false;
            left--;
        }
    }
    return left;
}

static int layerdx[3], layerdy[3], rings[3];
static std::vector<Item> itemsB, itemsA;
static int camera[2];

// A thing of no object whose drawings alternate (the balls of light with their trails at Mission 2's boss: one set in
// every second picture, another in those between): the picture before never has them, the one before that does. Then
// the whole of it is shown where the game draws it now. (The game shows a picture for two frames, so `before()` is the
// same picture as the last one planned: the one meant here was planned before that.)
struct Turn {
    uint64_t frame = 0;
    int n = 0;

    struct One {
        int h, x, y;
        uint32_t t[32];
    } c[96];
};

static Turn turns[2];
static int turnAt;

static void keepTurn(const Kept &kept, const int *own, const bool *layer) {
    if (turns[turnAt].frame == kept.frame) return; // planned already
    Turn &t = turns[turnAt ^= 1];
    t.frame = kept.frame;
    t.n = 0;
    for (int s = 1; s < 381 && t.n < 96; s++)
        if (lone(kept, own, layer, s)) {
            auto &column = t.c[t.n++];
            column.h = rowsof(kept, s);
            column.x = kept.mid[1][s] >> 7;
            column.y = kept.mid[0][s] >> 7;
            std::memcpy(column.t, &kept.tiles[64 * s], 4 * column.h);
        }
}

static bool turn60(Lone &l, int cx, int cy) {
    const Kept &kept = l.k;
    if (turns[turnAt].frame == kept.frame) return false;
    const Turn &p = turns[turnAt], &t = turns[turnAt ^ 1]; // The picture before, and the one before that
    if (!t.frame || t.frame >= p.frame || p.frame > l.o.frame || kept.frame - p.frame > 2 || kept.frame - t.frame > 4)
        return false;
    int left = 0;
    bool pal[256] = {};
    for (int s = 1; s < 381; s++)
        if (l.open[s]) {
            const int h = rowsof(kept, s);
            bool found = false;
            pal[kept.tiles[64 * s + 1] >> 8] = true;
            for (int i = 0; i < t.n && !found; i++)
                found = t.c[i].h == h && std::abs(d9(kept.mid[1][s] >> 7, t.c[i].x)) <= 32 &&
                    std::abs(d9(kept.mid[0][s] >> 7, t.c[i].y)) <= 32 &&
                    !std::memcmp(t.c[i].t, &kept.tiles[64 * s], 4 * h);
            if (!found && ++left > 2) return false;
        }
    // All of its colours: no part of it goes another way
    for (int s = 1; s < 381; s++)
        if (lone(kept, l.ownB, l.layer, s) && (l.open[s] || pal[kept.tiles[64 * s + 1] >> 8])) {
            l.fx[s] = cx;
            l.fy[s] = cy;
            l.open[s] = false;
            l.done[s] = true;
        }
    return true;
}

static bool plan() {
    Kept &k = now(), &o = before();
    int ownB[381], ownA[381], lost;
    why = "";
    static const uint32_t kOwn[3] = {0xA0A0, 0xC120, 0xE1A0};
    if (k.tiles.empty() || o.tiles.empty() || o.ram.size() != 65536 || k.ram.size() != 65536) {
        why = "first";
        return false;
    }
    items(o, itemsA, ownA, lost);
    items(k, itemsB, ownB, lost);
    int cam[2] = {0, 0};
    bool ground = false;
    int fx[381] = {}, fy[381] = {};
    bool layer[381] = {};
    auto seenAt = [&](const Kept &q, int s) {
        const int h = q.mid[0][s] & 63, x = q.mid[1][s] >> 7, y = (512 - (q.mid[0][s] >> 7)) & 511;
        return h && (x < 360 || x > 456) && (y < 240 || y + 16 * h > 512 + 16);
    };
    // The scenery: strips of a record (+26: its first sprite) that went the same way
    for (int g = 0; g < 3; g++) {
        layerdx[g] = layerdy[g] = rings[g] = 0;
        const int first = (k.ram[kOwn[g] + 0x26] << 8 | k.ram[kOwn[g] + 0x27]) + 1;
        if (first < 1 || first > 349 || (first != ((o.ram[kOwn[g] + 0x26] << 8) | o.ram[kOwn[g] + 0x27]) + 1)) continue;
        std::map<std::pair<int, int>, int> votes;
        int all = 0;
        for (int s = first; s < first + 32; s++)
            if (ownB[s] < 0 && (k.mid[0][s] & 63) && (o.mid[0][s] & 63) && !(k.mid[0][s] & 64)) {
                all++;
                votes[{d9(k.mid[1][s] >> 7, o.mid[1][s] >> 7), d9(k.mid[0][s] >> 7, o.mid[0][s] >> 7)}]++;
            }
        std::pair<int, int> d{0, 0};
        int n = 0;
        for (const auto &v : votes)
            if (v.second > n) {
                n = v.second;
                d = v.first;
            }
        if (all < 4) continue;
        if (n * 3 < all * 2) {
            why = "the scenery goes several ways";
            return false;
        }
        if (std::abs(d.first) > 32 || std::abs(d.second) > 100) {
            why = "the scenery jumps " + std::to_string(d.first) + " " + std::to_string(d.second);
            return false;
        }
        layerdx[g] = d.first;
        layerdy[g] = d.second;
        rings[g] = first;
        for (int s = first; s < first + 32; s++)
            if (ownB[s] < 0) {
                layer[s] = true;
                fx[s] = d.first;
                fy[s] = d.second;
            }
        if (!ground) {
            ground = true;
            cam[0] = d.first;
            cam[1] = d.second;
        }
    }

    // Each thing's own step when it was last followed, without the scenery's
    struct Way {
        uint64_t frame;
        int x, y;
    };

    static std::map<uint64_t, Way> ways;
    // 8 frames: smoke that is not drawn in every picture
    for (auto i = ways.begin(); i != ways.end();)
        i = i->second.frame >= k.frame || i->second.frame + 8 < k.frame ? ways.erase(i) : std::next(i);
    int fresh = 0; // What has only just appeared (shells, debris) cannot be known yet: it does not count below
    for (size_t i = 0; i < itemsB.size(); i++) {
        Item &item = itemsB[i];
        int same = 0, same0 = 0, cost = 97;
        const Item *b = nullptr;
        item.known = 0;
        item.dx = cam[0];
        item.dy = cam[1];
        for (const auto &q : itemsB) same += q.obj == item.obj;
        for (const auto &q : itemsA) same0 += q.obj == item.obj;
        for (const auto &q : itemsA) {
            if (q.obj != item.obj || (same == same0 && q.order != item.order)) continue;
            const int d = std::abs(item.x - q.x) + std::abs(d9(item.y, q.y));
            if (d < cost) {
                cost = d;
                b = &q;
            }
        }
        if (!b) {
            fresh += std::abs(item.x - 160) < 200;
            continue;
        }
        const int ox = item.x - b->x, oy = d9(item.y, b->y);
        if (agree(item, *b, ox, oy, item.dx, item.dy))
            item.known = 1;
        else { // Another picture of it: its own place, if what is drawn went the same way
            auto box = [](const Item &q, int &x, int &y) {
                int l = 999, r = -999, u = 999, d = -999;
                for (const auto *c : q.c) {
                    l = std::min(l, c->x);
                    r = std::max(r, c->x + 16);
                    const int v = d9(c->y, 128) + 128;
                    u = std::min(u, v);
                    d = std::max(d, v + 16 * c->h);
                }
                x = (l + r) / 2;
                y = (u + d) / 2;
            };
            int x, y, x0, y0;
            box(item, x, y);
            box(*b, x0, y0);
            if (std::abs(x - x0 - ox) <= 12 && std::abs(y - y0 + oy) <= 12) {
                const int u = ox - cam[0], v = oy - cam[1];
                const auto w = ways.find(uint64_t(item.obj) << 16 | uint32_t(item.order & 0xffff));
                // Its first long: the routine it runs
                const uint64_t id = uint64_t(item.obj) << 16 | uint32_t(item.order & 0xffff);
                const bool had = w != ways.end();
                const uint32_t at = item.obj & 0xffff;
                const bool other = at <= 0xfffc && std::memcmp(&o.ram[at], &k.ram[at], 4) != 0;
                // A trail is one thing with many drawings, each taking the place of the next: it stays together
                bool reborn = std::abs(u) + std::abs(v) >= 24 &&
                    (had ? (other || same == 1) && std::abs(u - w->second.x) + std::abs(v - w->second.y) >= 24 : other);
#ifdef TEST60
                static const bool old60 = std::getenv("REBORN_OLD");
                if (old60) reborn = false;
#endif
                // known: it is where the game shows it. One that does go on that way is followed from the next picture
                // on
                if (reborn) {
                    item.known = 4;
                    ways[id] = {k.frame, u, v};
                } else {
                    item.dx = ox;
                    item.dy = oy;
                    item.known = 2;
                }
            }
        }
    }
    for (const auto &item : itemsB)
        if (item.known == 1 || item.known == 2)
            ways[uint64_t(item.obj) << 16 | uint32_t(item.order & 0xffff)] = {
                k.frame, item.dx - cam[0], item.dy - cam[1]};
    for (auto &item : itemsB)
        if (item.known != 1)
            for (const auto &q : itemsB)
                if (q.obj == item.obj && q.known == 1) {
                    item.dx = q.dx;
                    item.dy = q.dy;
                    item.known = 3;
                    break;
                }
    int all = 0, know = 0, none = 0;
    for (const auto &item : itemsB)
        if (std::abs(item.x - 160) < 200) {
            all++;
            know += item.known != 0;
        }
    if (all >= 6 && (know * 2 < all - fresh || know * 5 < all)) {
        why = std::to_string(know) + " of " + std::to_string(all) + " objects known";
        return false;
    }
    Lone alone{o, k, ownA, ownB, layer, fx, fy};
    for (int s = 1; s < 381; s++) {
        if (ownB[s] >= 0) {
            fx[s] = itemsB[ownB[s]].dx;
            fy[s] = itemsB[ownB[s]].dy;
        } else if (!layer[s] && seenAt(k, s)) { // Of no object and no layer: its own way, if it is the same thing
            const int x = d9(k.mid[1][s] >> 7, o.mid[1][s] >> 7), y = d9(k.mid[0][s] >> 7, o.mid[0][s] >> 7);
            if (k.mid[0][s] & 64) continue;
            if ((k.mid[0][s] & 63) == (o.mid[0][s] & 63) && std::abs(x) <= 32 && std::abs(y) <= 32 &&
                !std::memcmp(&k.tiles[64 * s], &o.tiles[64 * s], 4 * std::min(32, k.mid[0][s] & 63))) {
                fx[s] = x;
                fy[s] = y;
            } else if (!same60(alone, s)) {
                alone.open[s] = true;
#ifdef TEST60
                static const bool say = std::getenv("FPS60_NONE");
                if (say)
                    fprintf(stderr, "[none] %llu slot %d x %d>%d y %d>%d h %d>%d tile %04x.%04x>%04x.%04x\n",
                        static_cast<unsigned long long>(k.frame), s, o.mid[1][s] >> 7, k.mid[1][s] >> 7,
                        (512 - (o.mid[0][s] >> 7)) & 511, (512 - (k.mid[0][s] >> 7)) & 511, o.mid[0][s] & 127,
                        k.mid[0][s] & 127, o.tiles[64 * s], o.tiles[64 * s + 1], k.tiles[64 * s], k.tiles[64 * s + 1]);
#endif
            }
        }
    }
    none = rest60(alone);
    bool turning = none > 2;
#ifdef TEST60
    static const bool oldt = std::getenv("TURN_OLD");
    if (oldt) turning = false;
#endif
    if (turning && turn60(alone, cam[0], cam[1])) {
        none = 0;
#ifdef TEST60
        if (std::getenv("TSAY"))
            fprintf(stderr, "[turn] %llu cam %d %d\n", static_cast<unsigned long long>(k.frame), cam[0], cam[1]);
#endif
    }
    keepTurn(k, ownB, layer);
    whole60(alone);
#ifdef TEST60
    if (static const bool all60 = std::getenv("FPS60_LONE"); all60) {
        fprintf(stderr, "[lone] picture %llu none %d\n", static_cast<unsigned long long>(k.frame), none);
        for (int s = 1; s < 381; s++)
            if (!layer[s] && (k.mid[0][s] & 63))
                fprintf(stderr, "[lone] slot %d of %d x %d y %d h %d tile %04x.%04x way %d %d%s\n", s,
                    ownB[s] < 0 ? -1 : int(itemsB[ownB[s]].obj), k.mid[1][s] >> 7, (512 - (k.mid[0][s] >> 7)) & 511,
                    k.mid[0][s] & 127, k.tiles[64 * s], k.tiles[64 * s + 1], fx[s], fy[s],
                    alone.grows[s]      ? " grows"
                        : alone.open[s] ? " open"
                                        : "");
    }
#endif
    if (none > 2) {
        why = std::to_string(none) + " columns of no object";
        return false;
    }
    for (int s = 1; s < 381; s++) {
        dx[s] = int16_t(-halfof(fx[s]));
        dy[s] = int16_t(-halfof(fy[s]));
    }
    // The strips of the scenery that were used again at the other side (see back)
    std::memset(back, 0, sizeof back);
    anyback = false;
    for (int g = 0; g < 3; g++)
        if (rings[g] && (layerdx[g] || layerdy[g]))
            for (int s = rings[g]; s < rings[g] + 32; s++) {
                if (ownB[s] >= 0 || ownA[s] >= 0 || (k.mid[0][s] & 64) || (o.mid[0][s] & 64) || !(o.mid[0][s] & 63))
                    continue;
                // Any of it between 8 and 312
                auto within = [](int x) {
                    x = ((x + 128) & 511) - 128;
                    return x > -8 && x < 312;
                };
                const int now_ = (k.mid[1][s] >> 7) - halfof(layerdx[g]),
                          was = (o.mid[1][s] >> 7) + layerdx[g] - halfof(layerdx[g]);
                if (((k.mid[0][s] & 63) && within(now_)) || !within(was)) continue;
                back[s] = anyback = true;
                dx[s] = int16_t(layerdx[g] - halfof(layerdx[g]));
                dy[s] = int16_t(layerdy[g] - halfof(layerdy[g]));
            }
#ifdef TEST60
    // The fault found in 1, on purpose: DOUBLES.md
    static const bool bug = std::getenv("FPS60_BUG");
    if (bug)
        for (int s = 1; s < 381; s++)
            if (ownA[s] >= 0 && !(k.mid[0][s] & 63) && (o.mid[0][s] & 63)) {
                back[s] = anyback = true;
                dx[s] = dy[s] = 0;
            }
#endif
    camera[0] = cam[0];
    camera[1] = cam[1];
    why = "ok " + std::to_string(know) + " of " + std::to_string(all) + " known, ground " + std::to_string(cam[0]) +
        " " + std::to_string(cam[1]);
    return true;
}

// The scroll records in this copy's work memory
static void places(std::vector<uint8_t> &r) {
    static const uint32_t kOwn[3] = {0xA0A0, 0xC120, 0xE1A0};
    for (int g = 0; g < 3; g++) {
        auto add = [&](uint32_t a, int d) {
            const uint16_t v = uint16_t((r[a] << 8 | r[a + 1]) + d);
            r[a] = uint8_t(v >> 8);
            r[a + 1] = uint8_t(v);
        };
        add(kOwn[g] + 0x14, -halfof(layerdx[g]));
        add(kOwn[g] + 0x18, halfof(layerdy[g]));
    }
}

// A drawing with every column past the old border (the game puts none of it in its list): as the same object's drawing
// nearest to it in the list before went, or, with none like it there, with the camera
static void past(uint64_t i, uint64_t last, int &x, int &y) {
    const Drawing &d = of[i & 8191];
    Item t{d.obj, 0, d.x, d.y, {}};
    std::vector<std::pair<uint64_t, Item>> old;
    uint64_t newest = 0;
    for (uint64_t k = upto; k-- > 0 && upto - k <= 2048;) {
        const auto &column = preclip::ring[k & 8191];
        if (column.frame + 8 < now().frame) break;
        const Drawing &q = of[k & 8191];
        if (q.obj != d.obj) continue;
        if (q.order == d.order) {
            t.c.push_back(&column);
            continue;
        }
        if (column.frame > last || column.frame + 4 < last || column.frame < newest) continue;
        newest = column.frame;
        auto p = std::find_if(old.begin(), old.end(), [&](const auto &o) { return o.first == q.order; });
        if (p == old.end()) p = old.insert(old.end(), {q.order, Item{q.obj, 0, q.x, q.y, {}}});
        p->second.c.push_back(&column);
    }
    int cost = 97;
    const Item *b = nullptr;
    for (const auto &o : old) {
        const int n = std::abs(t.x - o.second.x) + std::abs(d9(t.y, o.second.y));
        if (n < cost) {
            cost = n;
            b = &o.second;
        }
    }
    if (!b || !agree(t, *b, t.x - b->x, d9(t.y, b->y), x, y)) {
        x = camera[0];
        y = camera[1];
    }
}

// The ring's columns of this picture's drawings, the ones the game clips away among them
// A column of an older list that is not on the screen, but half a step back something would stand just where it was:
// what that list had in the margins beside it would be back for one picture. (Only then, and only an older list: at
// Mission 1's boss the newest one is still being handed to the chip some way down the screen, and its columns are not
// there yet either)
static bool ghost60(const Kept &kept, const preclip::Column &column, uint64_t list) {
#ifdef TEST60
    static const bool old = std::getenv("GHOST_OLD");
    if (old) return false;
#endif
    if (column.clipped || column.frame >= list || column.slot < 1 || column.slot >= 381) return false;
    const int x = kept.mid[1][column.slot] >> 7, v = kept.mid[0][column.slot], s = column.slot,
              h = ((-column.y & 511) << 7) | column.h;
    if (x == (column.x & 511) && v == h) return false;
    return ((x + dx[s]) & 511) == (column.x & 511) && (((((v >> 7) + dy[s]) & 511) << 7) | (v & 127)) == h;
}

static void move() {
    // last: when the list before was made
    put.clear();
    std::map<uint64_t, const Item *> by;
    std::map<uint64_t, std::pair<int, int>> ways;
    uint64_t last = 0, list = 0;
    for (const auto &item : itemsA)
        for (const auto *p : item.c) last = std::max(last, p->frame);
    for (const auto &item : itemsB)
        for (const auto *p : item.c) list = std::max(list, p->frame);
    for (uint64_t i = now().midTotal; i-- > 0 && now().midTotal - i <= 2048;) {
        const auto &column = preclip::ring[i & 8191];
        if (column.frame + 8 < now().frame) break;
        for (const auto &item : itemsB)
            for (const auto *p : item.c)
                if (p == &column) by[of[i & 8191].order] = &item;
    }
    // Their ways first: looked up among columns that have not been moved yet
    for (uint64_t i = std::max<uint64_t>(upto, 2048) - 2048; i < upto; i++) {
        const auto &column = preclip::ring[i & 8191];
        if (column.frame + 8 < now().frame || !column.clipped) continue;
        const Drawing &drawing = of[i & 8191];
        if (by.count(drawing.order) || ways.count(drawing.order)) continue;
        int x = 0, y = 0;
        const Item *kin = nullptr;
        for (const auto &item : itemsB)
            if (item.obj == drawing.obj && item.known) {
                kin = &item;
                break;
            }
        // One of an older list that the game still shows stays where it is
        if (column.frame > last || list <= last) {
            if (kin)
                x = kin->dx, y = kin->dy;
            else if (list > last)
                past(i, last, x, y);
        }
        ways[drawing.order] = {x, y};
    }
    for (uint64_t i = std::max<uint64_t>(upto, 2048) - 2048; i < upto; i++) {
        auto &column = preclip::ring[i & 8191];
        if (column.frame + 8 < now().frame) continue;
        const auto f = by.find(of[i & 8191].order);
        int x = 0, y = 0;
        if (f != by.end())
            x = f->second->dx, y = f->second->dy;
        else if (column.clipped) {
            const auto &w = ways[of[i & 8191].order];
            x = w.first;
            y = w.second;
        }
        if (i < now().midTotal && f == by.end() && ghost60(now(), column, list)) {
            put.push_back({uint32_t(i & 8191), column});
            column.h = -1;
            continue;
        }
        if (!x && !y) continue;
        put.push_back({uint32_t(i & 8191), column});
        column.x -= halfof(x);
        column.y = (column.y + halfof(y)) & 511;
        preclip::back60[i & 8191][0] = int16_t(halfof(x));
        preclip::back60[i & 8191][1] = int16_t(-halfof(y));
    }
}

static void unmove() {
    for (auto i = put.rbegin(); i != put.rend(); ++i)
        preclip::ring[i->first] = i->second, preclip::back60[i->first][0] = preclip::back60[i->first][1] = 0;
    put.clear();
}
