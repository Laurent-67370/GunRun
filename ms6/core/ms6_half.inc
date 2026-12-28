// Part of ms6_wide.inc's namespace: notes every quad the game sends to the graphics chip (8C012508, r4 = corners) with what it belongs to:
// a sprite piece's object (8C05E940 and 8C0794FE draw one object, r4), a background tile's slot, an animated picture's slot, or nothing (HUD, text).
namespace half
{
constexpr float FAR_OFF = 96.f;	// 640-wide units in one step: further than this is a jump
constexpr u32 PIECE = 0x8C3869D8, PIECE_END = 0x8C3BA9D8;
struct Owner { u32 obj, name; int x, y, camX, camY; u32 fn, at; };	// (fn: its routine, at: where its place is kept)
struct Quad { Vtx v[4]; int kind; u32 id, owner; int nth; u32 obj; bool known; float dx, dy; bool shade; };	// kind 0 HUD/other, 1 sprite piece, 2 tile, 3 animated picture
static Owner now, owners[2048];
static std::vector<Quad> cur, prev;
static std::map<u32, Owner> curObj, prevObj;
static std::map<u32, int> follows;	// object: 1 = its pieces move as its place and the camera say, 2 = they do not
struct Way { u16 step; int x, y; };
static std::map<u32, Way> ways;	// object: its own step (game pixels, without the camera's) when it was last followed
constexpr int SUDDEN = 24;	// game pixels in one step
static u32 step, prevStep = ~0u, stage, prevStage; static bool drawn;
static u16 word(u32 a) { return rd16(a); }

static void begin()	// first list of a step
{
	prev.swap(cur); cur.clear();
	prevObj.swap(curObj); curObj.clear();
	prevStep = step; prevStage = stage;
	step = word(0x8C386946); stage = word(0x8C3FB922);
}
static void object(u32 obj)
{
	const u32 p = rd32(obj + 136);
	now = { obj, rd32(obj), 0, 0, (s32)rd32(0x8C3F56B0) >> 16, (s32)rd32(0x8C3F56B4) >> 16, rd32(obj + 8), p };
	if (p >> 24 == 0x8C)
	{
		now.x = (s32)rd32(p + 20) >> 16;
		now.y = (s32)rd32(p + 24) >> 16;
	}
}
static void quad(u32 at, u32 count)
{
	if (count != 4 || cur.size() > 4000)
		return;
	if (drawn)
	{
		begin();
		drawn = false;
	}
	Quad q {};
	memcpy(q.v, &mem_b[at & RAM_MASK], sizeof(q.v));
	if (at >= PIECE && at < PIECE_END)
	{
		const int rec = (at - 8 - PIECE) / 104;
		q.kind = 1; q.id = rd32(PIECE + rec * 104) & 0xffff0000; q.id |= rd16(PIECE + rec * 104 + 4);
		q.obj = owners[rec].obj;
		curObj[q.obj] = owners[rec];
	}
	else if (at >= LIST_QUAD && at < LIST_QUAD + LIST_MAX * 96)
	{
		const int n = (at - LIST_QUAD) / 96;
		q.kind = 2; q.id = rd32(LIST_SLOT + n * 4);
	}
	else if (at >= 0x8C6E81E4 && at < 0x8C6E81E4 + 5 * 96)
		q.kind = 3, memcpy(&q.id, &q.v[0].z, 4);	// (by its row, not its slot: a slot goes on to another piece, and the piece added at the left borrows one)
	cur.push_back(q);
}
static bool sameShape(const Quad& a, const Quad& b)
{
	for (int i = 1; i < 4; i++)
		if (std::fabs((a.v[i].x - a.v[0].x) - (b.v[i].x - b.v[0].x)) > 0.01f || std::fabs((a.v[i].y - a.v[0].y) - (b.v[i].y - b.v[0].y)) > 0.01f)
			return false;
	return true;
}
// A shadow: the object's own pieces once more, flattened (to an eighth or a quarter, by stage). It stands on the ground while the object jumps
static bool shadow(const Quad& q) { return q.shade; }
static bool flat(const Quad& q)
{
	const float a = std::hypot(q.v[1].x - q.v[0].x, q.v[1].y - q.v[0].y), b = std::hypot(q.v[2].x - q.v[0].x, q.v[2].y - q.v[0].y);
	return std::min(a, b) < std::max(a, b) * 0.6f;
}
static void markShadows()
{
	std::set<std::pair<u32, u32>> full;
	for (const Quad& q : cur)
		if (q.kind == 1 && !flat(q)) full.emplace(q.obj, q.id);
	for (Quad& q : cur)
		q.shade = q.kind == 1 && flat(q) && full.count({ q.obj, q.id });
}
static const bool oldShadow = getenv("MS6_SHADOW_OLD") != nullptr;	// (tests: shadows move with the object)
static const bool oldAlone = getenv("MS6_ALONE_OLD") != nullptr;	// (tests: things that never show a picture twice stay at 30)
static const bool lookLog = getenv("MS6_HALFLOG") != nullptr;
static const bool oldWay = getenv("MS6_REBORN_OLD") != nullptr;	// (tests: without the rule)
static int nAlone, nReborn, nLeap, nNew, nTurn, nJump, nPlain, nLayer;	// (for the log)

// The game starts the graphics chip: how far did everything move since the last step
static void work()
{
	ms6half.ok = false;
	if (drawn || cur.empty())
		return;
	drawn = true;
	if (!ms6half.on)
		return;
	ms6half.at.clear();
	markShadows();
	nAlone = nReborn = nLeap = nNew = nTurn = nJump = nPlain = nLayer = 0;
	const char *why = nullptr;
	if (prev.empty() || (u16)(step - prevStep) != 1) why = "no step before";
	else if (stage != prevStage) why = "stage";
	// tiles: every layer (20 slots each) moves as one
	std::map<std::pair<int, int>, int> votes[4];
	std::multimap<u64, const Quad *> was;
	auto id = [](const Quad& q) { return (u64)q.kind << 60 | (u64)(q.kind == 1 ? q.obj & 0xffffff : 0) << 32 | q.id; };
	for (const Quad& q : prev)
		was.emplace(id(q), &q);
	auto best = [&](const Quad& q) -> const Quad * {	// the same picture nearest to this one
		auto r = was.equal_range(id(q)); const Quad *b = nullptr; float d = 1e9f;
		for (auto i = r.first; i != r.second; ++i)
			if (sameShape(q, *i->second))
			{
				const float e = std::fabs(q.v[0].x - i->second->v[0].x) + std::fabs(q.v[0].y - i->second->v[0].y);
				if (e < d) d = e, b = i->second;
			}
		return b;
	};
	auto rnd = [](float f) { return (int)std::lround(f * 4); };
	Ms6Shift layer[4] {}; bool haveLayer[4] {};
	if (!why)
	{
		for (const Quad& q : cur)
			if (q.kind == 2 && q.id < 80)
				if (const Quad *b = best(q))
					votes[q.id / 20][{ rnd(q.v[0].x - b->v[0].x), rnd(q.v[0].y - b->v[0].y) }]++;
		for (int l = 0; l < 4; l++)
		{
			int all = 0, top = 0;
			for (auto& v : votes[l])
			{
				all += v.second;
				if (v.second > top) top = v.second, layer[l] = { v.first.first / 4.f, v.first.second / 4.f };
			}
			haveLayer[l] = top > 0;
			if (all && top * 2 < all) why = "layers uneven";	// (the camera zooms)
			if (std::fabs(layer[l].dx) > FAR_OFF || std::fabs(layer[l].dy) > FAR_OFF) why = "camera jumped";
		}
		bool any = false; for (const Quad& q : cur) any |= q.kind == 2;
		if (any && !haveLayer[0] && !haveLayer[1] && !haveLayer[2]) why = "new scene";
	}
	if (!why)
	{
		std::map<u32, std::map<std::pair<int, int>, int>> pieces, shades;
		for (const Quad& q : cur)
			if (q.kind == 1)
				if (const Quad *b = best(q))
					(shadow(q) && !oldShadow ? shades : pieces)[q.obj][{ rnd(q.v[0].x - b->v[0].x), rnd(q.v[0].y - b->v[0].y) }]++;
		// The screen shakes (blasts, bosses): everything is drawn some dots aside, which no object's position tells. By how much this step: what
		// most of the objects seen again went further than their positions say (scenery counts too while the camera stands)
		static const bool oldShake = getenv("MS6_SHAKE_OLD") != nullptr;	// (tests)
		Ms6Shift shake {};
		if (!oldShake)
		{
			std::map<std::pair<int, int>, int> off; bool stands = true;
			for (auto& p : pieces)
			{
				auto a = curObj.find(p.first), b = prevObj.find(p.first);
				if (a == curObj.end() || b == prevObj.end() || a->second.name != b->second.name) continue;
				const Owner &n = a->second, &o = b->second; stands &= n.camX == o.camX && n.camY == o.camY;
				const std::pair<int, int> *to = nullptr; int most = 0, all = 0;
				for (auto& v : p.second) { all += v.second; if (v.second > most) most = v.second, to = &v.first; }
				if (most * 2 <= all) continue;
				off[{ to->first - 8 * ((n.x - o.x) - (n.camX - o.camX)), to->second + 8 * ((n.y - o.y) - (n.camY - o.camY)) }]++;
			}
			if (stands && !pieces.empty())
				for (int l = 0; l < 3; l++) if (haveLayer[l]) off[{ rnd(layer[l].dx), rnd(layer[l].dy) }]++;
			int top = 0; std::pair<int, int> by;
			for (auto& v : off) if (v.second > top) top = v.second, by = v.first;
			const auto none = off.find({ 0, 0 }); const int calm = none == off.end() ? 0 : none->second;
			if (top >= 2 && top > calm * 2 && by != std::pair<int, int>() && std::abs(by.first) <= 4 * 48 && std::abs(by.second) <= 4 * 48)
			{
				shake = { by.first / 4.f, by.second / 4.f };
				if (lookLog) printf("SHAKE step %u st %u by %g,%g: %d of %zu, not at all %d\n", step, stage, shake.dx, shake.dy, top, pieces.size(), calm);
			}
		}
		for (auto i = ways.begin(); i != ways.end(); )	// (8 steps: smoke that is not drawn in every one)
			i = (u16)(step - i->second.step) > 8 ? ways.erase(i) : std::next(i);
		// where each object's drawing is, whatever the picture (middle of its pieces, without the shadow)
		struct Box { float l = 1e9f, r = -1e9f, t = 1e9f, b = -1e9f; int n = 0; };
		std::map<u32, Box> box, boxWas;
		if (!oldAlone)
			for (int k = 0; k < 2; k++)
				for (const Quad& q : k ? prev : cur)
					if (q.kind == 1 && !shadow(q))
					{
						Box& b = (k ? boxWas : box)[q.obj];
						b.n++;
						for (const Vtx& v : q.v)
							b.l = std::min(b.l, v.x), b.r = std::max(b.r, v.x), b.t = std::min(b.t, v.y), b.b = std::max(b.b, v.y);
					}
		constexpr float ALONG = 24.f;	// (12 game pixels, as for 1 to 5)
		std::map<u32, Ms6Shift> apart;	// objects whose pieces went several ways: each its own, if near the object's
		std::map<u32, Ms6Shift> go; std::map<u32, int> how;	// 0 unknown, 1 known
		for (auto& c : curObj)
		{
			auto p = prevObj.find(c.first);
			if (p == prevObj.end() || p->second.name != c.second.name) { how[c.first] = 0; follows.erase(c.first); ways.erase(c.first); nNew++; continue; }
			const Owner &a = c.second, &b = p->second;
			const Ms6Shift say { 2.f * ((a.x - b.x) - (a.camX - b.camX)) + shake.dx, -2.f * ((a.y - b.y) - (a.camY - b.camY)) + shake.dy };
			auto m = pieces.find(c.first);
			// its place in memory was taken by a new thing of the same kind: a sudden jump against its own last step (none known: another routine)
			const int u = a.x - b.x, v = a.y - b.y;
			const auto w = ways.find(c.first); const bool had = w != ways.end();
			if (std::abs(u) + std::abs(v) >= SUDDEN && (had ? std::abs(u - w->second.x) + std::abs(v - w->second.y) >= SUDDEN : a.fn != b.fn || a.at != b.at))
			{
				const bool other = m == pieces.end();
				(other ? nReborn : nLeap)++;
				if (lookLog) printf("%s step %u st %u obj %x name %x fn %x>%x at %x>%x went %d,%d before %d,%d%s\n", other ? "REBORN" : "LEAP", step, stage, a.obj, a.name, b.fn, a.fn, b.at, a.at, u, v, had ? w->second.x : 0, had ? w->second.y : 0, had ? "" : " (none)");
				if (!oldWay)	// (the same picture too: falling pieces and puffs start again at another place with the picture they had)
				{
					how[c.first] = 0; follows.erase(c.first); ways[c.first] = { (u16)step, u, v };	// (one that does go on that way is followed from the next step on)
					continue;
				}
			}
			int f = follows.count(c.first) ? follows[c.first] : 0;
			if (m != pieces.end())
			{
				const std::pair<int, int> s { rnd(say.dx), rnd(say.dy) };
				if (m->second.count(s)) f = 1;
				else if (m->second.size() == 1 && m->second.begin()->second > 1) f = 2;
				if (f == 2 && m->second.size() == 1) { go[c.first] = { m->second.begin()->first.first / 4.f, m->second.begin()->first.second / 4.f }; how[c.first] = 1; }
			}
			// only a few pieces were found again, somewhere else in the new picture (a leg's tile used twice), while the whole stayed about where it was: not its way
			if (f == 2 && how[c.first] == 1 && box.count(c.first) && boxWas.count(c.first) && m->second.begin()->second * 2 < box[c.first].n)
			{
				const Box &n = box[c.first], &o = boxWas[c.first]; const Ms6Shift g = go[c.first];
				if (std::fabs((n.l + n.r - o.l - o.r) / 2 - g.dx) > ALONG || std::fabs((n.t + n.b - o.t - o.b) / 2 - g.dy) > ALONG)
				{
					if (lookLog) printf("FEW step %u st %u obj %x name %x fn %x>%x own %g,%g %d of %d pieces %g,%g drawing %g,%g\n", step, stage, a.obj, a.name, b.fn, a.fn, say.dx, say.dy, m->second.begin()->second, n.n, g.dx, g.dy, (n.l + n.r - o.l - o.r) / 2, (n.t + n.b - o.t - o.b) / 2);
					how[c.first] = 0; f = follows.count(c.first) ? follows[c.first] : 0; m = pieces.end();
				}
			}
			follows[c.first] = f;
			// its position went a long way, the drawing did not: another picture that hangs on another point of it
			const auto boxNow = box.find(c.first), boxThen = boxWas.find(c.first);
			const bool stray = f == 1 && std::abs(u) + std::abs(v) >= 8 && (m == pieces.end() || !m->second.count({ rnd(say.dx), rnd(say.dy) })) && boxNow != box.end() && boxThen != boxWas.end()
					&& (std::fabs((boxNow->second.l + boxNow->second.r - boxThen->second.l - boxThen->second.r) / 2 - say.dx) > ALONG
					|| std::fabs((boxNow->second.t + boxNow->second.b - boxThen->second.t - boxThen->second.b) / 2 - say.dy) > ALONG);
			if (stray)
			{
				if (lookLog) printf("STRAY step %u st %u obj %x name %x fn %x>%x own %g,%g drawing %g,%g\n", step, stage, a.obj, a.name, b.fn, a.fn, say.dx, say.dy,
						(boxNow->second.l + boxNow->second.r - boxThen->second.l - boxThen->second.r) / 2, (boxNow->second.t + boxNow->second.b - boxThen->second.t - boxThen->second.b) / 2);
				if (m != pieces.end() && m->second.size() == 1) go[c.first] = { m->second.begin()->first.first / 4.f, m->second.begin()->first.second / 4.f }, how[c.first] = 1;
				else { how[c.first] = 0; nTurn++; continue; }
			}
			else if (f == 1)
			{
				go[c.first] = say, how[c.first] = 1;
				if (!oldShake && m != pieces.end() && !m->second.count({ rnd(say.dx), rnd(say.dy) }))	// seen again a little aside: as it is drawn
				{
					const std::pair<int, int> *to = nullptr; int most = 0, all = 0;
					for (auto& v : m->second) { all += v.second; if (v.second > most) most = v.second, to = &v.first; }
					if (most * 2 > all && std::fabs(to->first / 4.f - say.dx) <= ALONG && std::fabs(to->second / 4.f - say.dy) <= ALONG) go[c.first] = { to->first / 4.f, to->second / 4.f };
				}
			}
			else if (!how[c.first] && !oldAlone && box.count(c.first) && boxWas.count(c.first) && (say.dx || say.dy || m != pieces.end()))
			{
				// another picture every step, never the same twice: its own place counts, if the drawing went that way too (the rule of 1 to 5)
				const Box &n = box[c.first], &o = boxWas[c.first];
				if (std::fabs((n.l + n.r - o.l - o.r) / 2 - say.dx) <= ALONG && std::fabs((n.t + n.b - o.t - o.b) / 2 - say.dy) <= ALONG)
				{
					go[c.first] = say, how[c.first] = 1, nAlone++;
					if (m != pieces.end()) apart[c.first] = say;
				}
			}
			if (f != 1 && !how[c.first])
			{
				nTurn++;
				if (lookLog && (say.dx || say.dy || (m != pieces.end() && (m->second.size() > 1 || m->second.begin()->first != std::pair<int, int>()))))
				{
					printf("UNSURE step %u st %u name %x fn %x own %g,%g pieces", step, stage, a.name, a.fn, say.dx, say.dy);
					if (m != pieces.end()) for (auto& w : m->second) printf(" %d:%g,%g", w.second, w.first.first / 4.f, w.first.second / 4.f);
					printf("\n");
				}
			}
			if (how[c.first] && (std::fabs(go[c.first].dx) > FAR_OFF || std::fabs(go[c.first].dy) > FAR_OFF)) how[c.first] = 0, nJump++;
			if (how[c.first]) ways[c.first] = { (u16)step, u, v };
		}
		static const char *pieceLog = getenv("MS6_PIECELOG");	// (tests: "object from-to" in hex, steps: every piece of it)
		if (pieceLog)
		{
			static u32 o, a, b; static const int n = sscanf(pieceLog, "%x %u-%u", &o, &a, &b);
			if (n == 3 && step >= a && step <= b)
				for (const Quad& q : cur)
					if (o && q.kind == 1 && (q.obj == o || o == ~0u))
						printf("PIECE step %u obj %x name %x own %d,%d cam %d,%d id %x at %g,%g to %g,%g z %g go %g,%g how %d\n", step, q.obj, curObj[q.obj].name, curObj[q.obj].x, curObj[q.obj].y, curObj[q.obj].camX, curObj[q.obj].camY, q.id, q.v[0].x, q.v[0].y, q.v[3].x, q.v[3].y, q.v[0].z, go[q.obj].dx, go[q.obj].dy, how[q.obj]);
		}
		std::map<u32, Ms6Shift> rows;	// animated pictures: how far each row went
		auto near3 = [&](const Quad& q) { const Quad *b = best(q); return b && std::fabs(q.v[0].x - b->v[0].x) <= FAR_OFF && std::fabs(q.v[0].y - b->v[0].y) <= FAR_OFF ? b : nullptr; };
		for (const Quad& q : cur)
			if (q.kind == 3)
				if (const Quad *b = near3(q)) rows[q.id] = { q.v[0].x - b->v[0].x, q.v[0].y - b->v[0].y };
		for (Quad& q : cur)
		{
			Ms6Shift s {};
			if (q.kind == 1) { if (!how[q.obj]) continue;
				s = go[q.obj];
				if (apart.count(q.obj) && !shadow(q))
					if (const Quad *b = best(q))
						if (std::fabs(q.v[0].x - b->v[0].x - s.dx) <= ALONG && std::fabs(q.v[0].y - b->v[0].y - s.dy) <= ALONG)
							s = { q.v[0].x - b->v[0].x, q.v[0].y - b->v[0].y };
				if (!oldShadow && shadow(q))	// (sideways with the object; up and down as the shadow itself went, or as the ground does)
				{
					const Owner &a = curObj[q.obj], &b = prevObj[q.obj]; s.dy = 2.f * (a.camY - b.camY) + shake.dy;
					auto m = shades.find(q.obj); int top = 0;
					if (m != shades.end()) for (auto& v : m->second) if (v.second > top && std::abs(v.first.second) <= 4 * 16) top = v.second, s.dy = v.first.second / 4.f;
				}
			}
			else if (q.kind == 2) { if (q.id >= 80 || !haveLayer[q.id / 20]) { nLayer++; continue; } s = layer[q.id / 20]; }
			else if (q.kind == 3)
			{
				const auto row = rows.find(q.id);	// (one that has just come in goes with its neighbours: they share corners)
				if (row == rows.end()) { nLayer++; continue; }
				s = row->second;
			}
			else
			{
				bool stood = false;
				if (lookLog)
					for (const Quad& p : prev)
						stood |= p.kind == 0 && p.v[0].x == q.v[0].x && p.v[0].y == q.v[0].y;
				nPlain += lookLog && !stood;
				continue;
			}
			q.known = true; q.dx = s.dx; q.dy = s.dy;
			for (const Vtx& v : q.v)
				ms6half.at[Ms6Half::key(v.x, v.y, v.z)] = s;
		}
		if (pieceLog && !strncmp(pieceLog, "0 ", 2))	// ("0 from-to": the shadows and other flat pieces of all)
		{
			u32 a = 0, b = 0; sscanf(pieceLog, "0 %u-%u", &a, &b);
			if (step >= a && step <= b)
				for (const Quad& q : cur)
					if (q.kind == 1)
					{
						const float w = std::hypot(q.v[1].x - q.v[0].x, q.v[1].y - q.v[0].y), h = std::hypot(q.v[2].x - q.v[0].x, q.v[2].y - q.v[0].y);
						if (std::min(w, h) * 2 < std::max(w, h))
							printf("FLAT step %u obj %x name %x id %x at %g,%g size %g,%g moved %g,%g known %d object %g,%g shadow %d\n", step, q.obj, curObj[q.obj].name, q.id, q.v[0].x, q.v[0].y, w, h, q.dx, q.dy, q.known, go[q.obj].dx, go[q.obj].dy, shadow(q));
					}
		}
		ms6half.ok = true;
	}
	if (lookLog)
	{
		int n[4] {}, k = 0; for (const Quad& q : cur) n[q.kind]++, k += q.known;
		printf("HALF step %u st %u quads %zu hud %d pieces %d tiles %d anim %d known %d; objects %zu new %d unsure %d jump %d reborn %d leap %d alone %d; layers", step, stage, cur.size(), n[0], n[1], n[2], n[3], k, curObj.size(), nNew, nTurn, nJump, nReborn, nLeap, nAlone);
		for (int i = 0; i < 4; i++) if (haveLayer[i]) printf(" %g,%g", layer[i].dx, layer[i].dy);
		printf("; hud elsewhere %d; drawn before: %d of %d corners, %d moved%s%s\n", nPlain, ms6half.found, ms6half.corners, ms6half.moved, why ? "; own picture: " : "", why ? why : "");
	}
}
}
