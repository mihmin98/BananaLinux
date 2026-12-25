// aria-rules (kiwami): works out which ways through the castle of Castlevania: Aria of Sorrow (USA) need which souls,
// and writes them as the Aria companion's rules (kiwami/rootfs/usr/share/banana/companions/aria/rules.txt). Run on a PC
// by aria-rules.sh, with the player's ROM; what it writes is numbers only, nothing of the game's text or graphics.
//
// The castle is a graph. A node is a way into a room: an exit of the room before it (one node for each separate opening
// of the exit). From every node Soma is moved over the room's collision map, in every way the buttons allow, until no
// new place is found; the exits and items met on the way are what the node leads to. That is done for each set of
// slide, double jump, dive kick and high jump, with at most one guardian soul (Flying Armor, Giant Bat, Black Panther)
// and one enchanted soul (Undine, Skula): 192 sets, smallest first, keeping only the smallest that get somewhere.
// The speeds, gravity, water and currents are the game's, read from the MIT decompilation (ui/src/kiwami/aria/NOTICE).
//
// Positions are told apart by 4 px and a few ranges of speed, and enemies aren't there: what a save shows to be
// possible and the walk doesn't find, or the other way round, is put right by hand in aria-fixes.txt.
// MIT, as the rest of the fork outside gbpk/.
#include "kiwami/aria/rom.h"
#include "kiwami/aria/romfile.h"
#include "nds/nitro.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <sstream>
#include <fstream>
#include <thread>

using namespace banana::kiwami::aria;

namespace
{
// ---- what Soma can do -------------------------------------------------------------------------------------------

enum : uint8_t { SLIDE = 1, DOUBLE_JUMP = 2, KICK = 4, HIGH_JUMP = 8 };	// (rules.h has the same numbers)
// guardian souls, one at a time; a CHARGE is any of Devil, Curly and Manticore, and is only in the corrections
enum : uint8_t { FLYING_ARMOR = 1, GIANT_BAT = 2, BLACK_PANTHER = 3, CHARGE = 4 };
enum : uint8_t { UNDINE = 1, SKULA = 2 };									// enchanted souls, one at a time
constexpr uint8_t set(int abilities, int guardian, int enchanted) { return (uint8_t)(abilities | (guardian * 3 + enchanted) << 4); }
constexpr int guardian(uint8_t s) { return (s >> 4) / 3; }
constexpr int enchanted(uint8_t s) { return (s >> 4) % 3; }
int sizeOf(uint8_t s) { return __builtin_popcount(s & 15) + !!guardian(s) + !!enchanted(s); }
// every soul of a is in b too
bool within(uint8_t a, uint8_t b)
{
	return !(a & ~b & 15) && (!guardian(a) || guardian(a) == guardian(b)) && (!enchanted(a) || enchanted(a) == enchanted(b));
}

// ---- the rooms --------------------------------------------------------------------------------------------------

// what is at a pixel for Soma's feet there, worked out once for every pixel
enum : uint16_t
{
	SOLID = 1, WATER = 2,
	GROUND = 4,			// solid under the middle or either side of the feet
	LEDGE = 8,			// the top of something that holds from above only, there too
	SURFACE = 0x10,		// the top of the water, there too (it holds with Undine)
	STAND = 0x20, BAT_FITS = 0x40, CROUCH_FITS = 0x80,		// the body's box fits: 31, 15 and 24 px high
	WALK = 0x100, FLY = 0x200, SLIDE_FITS = 0x400, SLIDE_AIR = 0x800,	// no wall beside: 31 px from 9 or 3 up, 14 px from 9 or 3
	HEAD = 0x1000, HEAD_HIGH = 0x2000,		// a ceiling at 31 px, and at 23 (the high jump's box)
};
constexpr int MARGIN = 80;

struct Rect { int x0, y0, x1, y1; };		// the last ones excluded
struct Current { int type, x, y, w, h; };	// 0 pushes to the right, 1 too strong to swim, 2 throws back
const std::vector<Current> CURRENTS[3] = {
	{ { 2, 0x158, 0x440, 0x30, 0x90 }, { 1, 0x178, 0xA0, 0x40, 0x3A0 } },
	{ { 1, 0x58, 0x190, 0x28, 0x110 }, { 0, 0x200, 0x190, 0x60, 0x60 }, { 1, 0x200, 0x1C0, 0x40, 0x80 }, { 1, 0x2A0, 0x250, 0x30, 0x60 },
		{ 1, 0x2D0, 0x210, 0x30, 0x90 }, { 1, 0x480, 0x190, 0x30, 0xE0 } },
	{ { 1, 0x58, 0x2F0, 0x28, 0x70 } },
};

struct Shape		// a room's pixels, with its gate shut or open
{
	int w = 0, h = 0;	// px, with the margins
	std::vector<uint16_t> px;
	uint16_t at(int x, int y) const
	{
		x = std::clamp(x + MARGIN, 0, w - 1), y = std::clamp(y + MARGIN, 0, h - 1);
		return px[(size_t)y * w + x];
	}
};

// what shuts a way: of the whole room (nothing beyond it until it is open) or of a place in it (blocks)
struct Gate
{
	char type = 0;		// B: a boss of the mask beaten, whole room; A: an ability soul, whole room; D: a boss of the mask, blocks;
						// W: a breakable wall, blocks; F: a game flag, blocks, set by reaching the key; 0 none
	int value = 0;
	std::vector<Rect> blocks;
	Rect key = { 0, 0, 0, 0 };
	bool whole() const { return type == 'B' || type == 'A'; }
};

// an opening of an exit: tiles, along the edge it is left over. Most exits are outside the room; a few are a screen
// inside its rectangle that belongs to another room, which can have an edge on more than one side
struct Way { int exit = 0, from = 0, to = 0; int dx = 0, dy = 0; };
struct Jump { Rect in; int room, x, y; };			// the realm's portals and vortex

struct Place
{
	const Room* room = nullptr;
	int w = 0, h = 0;				// screens
	std::vector<Way> ways;
	std::vector<Jump> jumps;
	std::vector<int> nodes;			// of the ways, then of the jumps
	std::vector<int> items;			// Rom::placed's indices
	std::vector<Current> currents;
	std::vector<std::pair<int, int>> candles;	// a dive kick bounces off them
	std::vector<int> inside;		// screens of its rectangle that aren't its own
	Gate gate;
	Shape shape[2];					// its gate shut, open (the same one, only [1], without blocks)
	int targets() const { return (int)(nodes.size() + items.size() + 1); }	// the last one: the gate's key
};

struct State { float x, y, vx, vy, ay; uint8_t f; };
enum : uint8_t { ON_GROUND = 1, JUMPED = 2, RISING = 4, BAT = 8, DIVING = 16 };	// (JUMPED: the second jump is used)

struct Node		// room `from` left by its way, into `room`
{
	int from = 0, way = 0, room = 0;
	std::vector<State> seeds;
	bool fed = false;		// entered with whatever speed and height it was left with: a way up, or an opening high enough to matter
};

std::shared_ptr<const Rom> rom;
std::vector<Place> places;
std::vector<Node> nodes;

int widthPx(const Place& p) { return p.w == 1 ? 241 : p.w * 256; }

void drawShape(Place& p, const Collision& c, bool open)
{
	Shape& s = p.shape[open];
	s.w = p.w * 256 + 2 * MARGIN, s.h = p.h * 256 + 2 * MARGIN;
	int tw = p.w == 1 ? 30 : p.w * 32, th = p.h == 1 ? 26 : p.h * 32;
	std::vector<uint8_t> raw((size_t)s.w * s.h);	// 1 solid, 2 water, 4 a ledge's top
	auto tile = [&](int x, int y) { return c.at(std::clamp(x >> 3, 0, tw - 1), std::clamp(y >> 3, 0, th - 1)); };
	for (int py = 0; py < s.h; py++)
		for (int px = 0; px < s.w; px++)
		{
			int x = px - MARGIN, y = py - MARGIN;
			uint8_t t = tile(x, y);
			bool solid = false;
			if (t == TILE_BLOCK) solid = true;
			else if (t & TILE_SLOPE)
			{
				int up = ((t & TILE_BASE) >> 3) + ((((t & TILE_FLIP) ? 7 - x : x) & 7) >> ((t >> 6) - 1));
				solid = t & TILE_SOLID ? (y & 7) <= up : (y & 7) >= up;
			}
			else solid = t & TILE_SOLID;
			uint8_t& r = raw[(size_t)py * s.w + px];
			r = solid;
			if (!solid && t != TILE_BLOCK && (t & TILE_WATER)) r |= 2;
			if (!(y & 7) && t != TILE_BLOCK && (t & TILE_FLOOR) && !(t & (TILE_SLOPE | TILE_SOLID | TILE_WATER))) r |= 4;
		}
	auto fill = [&](const Rect& q, uint8_t bit)
	{
		for (int y = std::max(q.y0, -MARGIN); y < std::min(q.y1, s.h - MARGIN); y++)
			for (int x = std::max(q.x0, -MARGIN); x < std::min(q.x1, s.w - MARGIN); x++)
				raw[(size_t)(y + MARGIN) * s.w + x + MARGIN] |= bit;
	};
	auto top = [&](int x0, int x1, int y) { fill({ x0, y, x1 + 1, y + 1 }, 4); };
	if (!open)
		for (const Rect& b : p.gate.blocks) fill(b, 1);
	for (const Entity& e : p.room->entities)
	{
		if (e.kind != ENT_OBJECT) continue;
		int p0 = (int16_t)e.p0;
		if (e.id == 41)			// a platform that goes up and down: anywhere on its way
			for (int y = std::min<int>(e.y, p0); y <= std::max<int>(e.y, p0); y += 8) top(e.x - 16, e.x + 16, y - (e.p1 >= 2 ? 8 : 0));
		else if (e.id == 42) top(std::min<int>(e.x, p0) - 16, std::max<int>(e.x, p0) + 16, e.y - (e.p1 >= 2 ? 8 : 0));
		else if (e.id == 50) top(e.x - (e.p1 ? 8 : 16), e.x + (e.p1 ? 8 : 16), e.y - 8);
		else if (e.id == 54 || e.id == 13 || e.id == 52)	// they turn or swing
			for (int d = -56; d <= 56; d += 16) top(e.x - 40, e.x + 40, e.y + d);
		else if (e.id == OBJ_ELEVATOR)
			for (int y = 48; y < p.h * 256; y += 8) top(e.x - 24, e.x + 24, y);
		else if (e.id == 14 || e.id == 1) top(e.x - 8, e.x + 8, e.y - 16);
		else if (e.id == OBJ_INPUT_CHALLENGE) top(e.x - 16, open ? p.w * 256 - 128 : e.x + 16, 157);	// (it carries whoever answers)
	}
	auto at = [&](int x, int y) { return raw[(size_t)std::clamp(y + MARGIN, 0, s.h - 1) * s.w + std::clamp(x + MARGIN, 0, s.w - 1)]; };
	auto sol = [&](int x, int y) { return at(x, y) & 1; };
	auto box = [&](int x, int y, int h)
	{
		for (int dy = 1; dy <= h; dy += 7)
			if (sol(x - 5, y - dy) || sol(x + 5, y - dy)) return false;
		return !sol(x - 5, y - h) && !sol(x + 5, y - h);
	};
	auto beside = [&](int x, int y, int h, int from)
	{
		for (int dy = from; dy <= h; dy += 6)
			if (sol(x - 6, y - dy) || sol(x + 6, y - dy)) return false;
		return true;
	};
	auto surface = [&](int x, int y) { return (at(x, y) & 2) && !(at(x, y - 1) & 2); };
	s.px.assign(raw.size(), 0);
	for (int py = 0; py < s.h; py++)
		for (int px = 0; px < s.w; px++)
		{
			int x = px - MARGIN, y = py - MARGIN;
			uint16_t v = 0;
			if (sol(x, y)) v |= SOLID;
			if (at(x, y) & 2) v |= WATER;
			if (sol(x, y) || sol(x - 5, y) || sol(x + 5, y)) v |= GROUND;
			if ((at(x, y) | at(x - 5, y) | at(x + 5, y)) & 4) v |= LEDGE;
			if (surface(x, y) || surface(x - 5, y) || surface(x + 5, y)) v |= SURFACE;
			if (box(x, y, 31)) v |= STAND;
			if (box(x, y, 15)) v |= BAT_FITS;
			if (box(x, y, 24)) v |= CROUCH_FITS;
			if (beside(x, y, 31, 9)) v |= WALK;
			if (beside(x, y, 31, 3)) v |= FLY;
			if (beside(x, y, 14, 9)) v |= SLIDE_FITS;
			if (beside(x, y, 14, 3)) v |= SLIDE_AIR;
			if (sol(x - 5, y - 31) || sol(x + 5, y - 31)) v |= HEAD;
			if (sol(x - 5, y - 23) || sol(x + 5, y - 23)) v |= HEAD_HIGH;
			s.px[(size_t)py * s.w + px] = v;
		}
}

// ---- moving -----------------------------------------------------------------------------------------------------

// the game's own move from a room to the next: where leaving by an exit puts Soma
State enter(const Exit& e, const State& s)
{
	int x = (int)std::floor(s.x), y = (int)std::floor(s.y), rx = x, ry;
	if (rx < 0) rx += 0xF0;
	else { rx &= 0xFF; if (rx > 0xF0) rx -= 0xF0; }
	if (y < 0x30) ry = y + 0x70;
	else { ry = (y - 0x30) & 0xFF; if (ry > 0xA0) ry -= 0xA0; }
	const Room& to = rom->rooms[e.room];
	State q = s;
	int right = (to.w == 1 ? 240 : to.w * 256) - 2, bottom = (to.h == 1 ? 0xD0 : to.h * 256 - 0x30) - 1;
	q.x = (float)std::clamp(e.cameraX + rx + e.offsetX, 1, right);
	q.y = (float)std::clamp(e.cameraY + ry + 0x30, 0x31, bottom);
	if (q.f & ON_GROUND) q.f = 0, q.vy = 0, q.ay = -.0625f;
	return q;
}

struct Mover
{
	const Place& p;
	const Shape& s;
	uint8_t souls;
	bool can(uint8_t a) const { return souls & a; }

	bool out(const State& q, int& cx, int& cy) const
	{
		int x = (int)std::floor(q.x), y = (int)std::floor(q.y);
		if (!(x < 0 || x >= widthPx(p) || y < 0x30 || (p.h == 1 ? y > 0xD0 : y > p.h * 256 - 0x30)))
		{
			cx = x >> 8, cy = y >> 8;
			return !p.inside.empty() && std::count(p.inside.begin(), p.inside.end(), cy * p.w + cx);
		}
		cx = p.w == 1 && x > 240 ? 1 : x >> 8;
		if (p.h > 1) cy = y < 0x30 ? (y - 0x30) >> 8 : y > p.h * 256 - 0x30 ? (y + 0x30) >> 8 : y >> 8;
		else cy = ((y - 0x30) >> 8) + (y > 0xD0);
		return true;
	}
	bool isOut(const State& q) const { int a, b; return out(q, a, b); }
	bool current(const State& q, int type) const
	{
		for (const Current& c : p.currents)
			if (c.type == type && q.x >= c.x && q.x <= c.x + c.w && q.y >= c.y && q.y <= c.y + c.h) return true;
		return false;
	}
	// something to stand on from above with its top between two heights of the feet
	bool ledge(int x, int y0, int y1) const
	{
		uint16_t want = LEDGE | (enchanted(souls) == UNDINE ? SURFACE : 0);
		for (int y = y0 + 1; y <= y1; y++)
			if (s.at(x, y) & want) return true;
		return false;
	}

	enum : int { JUMP = 1, HOLD = 2, HIGH = 4, DROP = 8, BAT_KEY = 16, GLIDE = 32, DIVE = 64 };
	// one frame; false when Soma can't be there
	bool frame(State& q, int dir, int act, int vertical) const
	{
		int x = (int)std::floor(q.x), y = (int)std::floor(q.y);
		bool deep = s.at((int)q.x, (int)q.y - 25) & WATER, wet = s.at((int)q.x, (int)q.y - 8) & WATER;
		bool strong = deep && (current(q, 1) || current(q, 2)), swim = deep && enchanted(souls) != SKULA && !strong, bat = q.f & BAT;
		if ((deep || bat) && current(q, 2)) q.vx = q.vy = -3, q.f = JUMPED, bat = false, dir = -1;
		if (bat)
		{
			if ((act & BAT_KEY) || wet) { q.f = JUMPED, q.vy = 0, q.ay = -.125f; return true; }
			float nx = q.x + 2 * dir, ny = q.y + 2 * vertical;
			if ((s.at((int)std::floor(nx), y) & (BAT_FITS | SOLID)) == BAT_FITS) q.x = nx;
			if ((s.at((int)std::floor(q.x), (int)std::floor(ny)) & (BAT_FITS | SOLID)) == BAT_FITS) q.y = ny;
			return true;
		}
		if ((act & BAT_KEY) && guardian(souls) == GIANT_BAT && !deep && !wet) { q.f = BAT; return true; }
		if (q.f & DIVING)
		{
			if (deep) q.f = JUMPED;
			else
			{
				float nx = q.x + q.vx;
				if ((s.at((int)std::floor(q.x + q.vx / 2), y) & FLY) && (s.at((int)std::floor(nx), y) & FLY)) q.x = nx;
				else q.vx = 0;
				if (isOut(q)) return true;
				for (const auto& [cx, cy] : p.candles)
				{
					float x0 = q.vx > 0 ? q.x + 6 : q.vx < 0 ? q.x - 26 : q.x - 6, w = q.vx != 0 ? 20.f : 12.f;
					if (x0 >= cx + 6 || x0 + w <= cx - 6 || q.y - 8 >= cy || q.y + 8 <= cy - 8) continue;
					q.f = 0, q.vx = 0, q.vy = -3.5f, q.ay = -.125f;
					return true;
				}
				q.vy = std::min(6.f, q.vy + .125f);
				fall(q);
				return true;
			}
		}
		float speed = guardian(souls) == BLACK_PANTHER && !deep ? 3.f : 1.5f;
		bool low = false;
		if (q.f & ON_GROUND)
		{
			if ((act & HIGH) && can(HIGH_JUMP)) q.f = RISING, q.vy = strong ? -2.5f : -10.f, q.ay = 0;
			else if (act & JUMP)
			{
				if (s.at(x, y) & STAND) q.f = 0, q.vy = strong ? -1.234f : -4.953f, q.ay = 0;
			}
			else if ((act & DROP) && !(s.at(x, y + 1) & GROUND)) q.y += 2, q.f = 0, q.vy = 0, q.ay = -.0625f;
		}
		else if ((act & HIGH) && can(HIGH_JUMP) && !(q.f & RISING)) q.f = (q.f & JUMPED) | RISING, q.vy = strong ? -2.5f : -10.f, q.ay = 0;
		else if ((act & JUMP) && swim) q.vy = -4.875f, q.f &= ~JUMPED;
		else if ((act & DIVE) && can(KICK) && (q.f & JUMPED) && dir) { q.f = JUMPED | DIVING, q.vx = 4.f * dir, q.vy = 4.875f; return true; }
		else if ((act & JUMP) && can(DOUBLE_JUMP) && !(q.f & JUMPED) && !strong) q.f = JUMPED, q.vy = deep ? -4.5f : -4.125f, q.ay = .078f;

		y = (int)std::floor(q.y);
		if ((q.f & ON_GROUND) && !(s.at(x, y) & STAND)) low = true;
		if (low && !can(SLIDE)) return false;
		float nx = q.x + ((q.f & RISING) && q.vy < 0 ? 0 : dir * speed);
		if (deep && current(q, 0)) nx += .5f;
		if (nx != q.x)
		{
			auto fits = [&](float to)
			{
				uint16_t v = s.at((int)std::floor(to), y);
				if (!(q.f & ON_GROUND)) return (v & FLY) != 0;
				bool slide = low || (can(SLIDE) && !(s.at((int)std::floor(to), y - 8) & CROUCH_FITS));
				return (v & (slide ? SLIDE_FITS : WALK)) != 0;
			};
			if (fits(nx)) q.x = nx;
			else if (fits(q.x + dir)) q.x += dir;
		}
		if (isOut(q)) return true;
		if (q.f & ON_GROUND)		// along the floor
		{
			x = (int)std::floor(q.x);
			int up = 0;
			while (up < 8 && (s.at(x, y - up) & SOLID)) up++;
			if (up == 8 && (s.at(x, y - 8) & SOLID)) return false;
			if (up) { q.y = (float)(y - up); return true; }
			for (int d = 1; d <= 6; d++)
				if (s.at(x, y + d) & (d <= 2 ? GROUND : SOLID)) { q.y = (float)(y + d - 1); return true; }
			if (ledge(x, y - 1, y + 4)) return true;
			q.f = 0, q.vy = 0, q.ay = -.0625f;
			return true;
		}
		if (swim && !(q.f & RISING))
		{
			bool head = !(s.at((int)q.x, (int)q.y - 26) & WATER);
			if (q.vy < -1) q.vy += .25f;
			else if (q.vy > -1) q.vy = std::max(-1.f, q.vy - .5f);
			if (head && q.vy < 0 && q.vy >= -1) q.vy = 0;
		}
		else
		{
			bool held = act & HOLD;
			if (!(q.f & RISING))
			{
				if (q.vy < -.25f && !held) q.vy = -.25f, q.ay = -.125f;
				if (held && q.vy >= -1.75f && q.vy <= .125f) q.ay = std::max(-.125f, q.ay - .03125f);
			}
			if ((((act & GLIDE) && guardian(souls) == FLYING_ARMOR && !deep) || deep) && q.vy > .156f) q.vy -= .156f;
			if (strong) q.vy += .375f;
			if (q.vy <= .125f) q.vy += .125f;
			q.vy += .1016f;
			if (q.vy > 0) q.vy += q.ay, q.ay = std::min(.0625f, q.ay + .0156f);
			q.vy = std::min(6.f, q.vy);
			if ((q.f & RISING) && q.vy > (deep ? .5f : 1.125f)) q.f &= ~RISING;
		}
		if (q.vy < 0) rise(q);
		else fall(q);
		return true;
	}
	void rise(State& q) const
	{
		uint16_t head = q.f & RISING ? HEAD_HIGH : HEAD;
		int x = (int)std::floor(q.x);
		float to = q.y + q.vy;
		for (float at = q.y; at > to - 1; at -= 4)
		{
			float h = std::max(at, to);
			if (!(s.at(x, (int)h) & head)) continue;
			for (int k = 0; k < 12 && (s.at(x, (int)h) & head); k++) h += 1;
			to = h, q.vy = .0625f, q.ay = -.125f, q.f &= ~RISING;
			break;
		}
		q.y = to;
	}
	void fall(State& q) const
	{
		int x = (int)std::floor(q.x), y0 = (int)std::floor(q.y), y1 = (int)std::floor(q.y + q.vy);
		for (int y = y0 + 1; y <= y1 + 1; y++)
			if ((s.at(x, y) & GROUND) || ledge(x, y - 1, y))
			{
				q.y = (float)std::max(y - 1, y0), q.f = ON_GROUND, q.vx = q.vy = 0;
				return;
			}
		q.y += q.vy;
	}
};

// ---- a walk through a room from one node ------------------------------------------------------------------------

struct Found { uint64_t targets = 0, cells = 0; bool operator==(const Found& o) const { return targets == o.targets && cells == o.cells; }
	void add(const Found& o) { targets |= o.targets, cells |= o.cells; }
	bool covers(const Found& o) const { return !(o.targets & ~targets) && !(o.cells & ~cells); } };

struct Walk		// what one node leads to with one set of souls, as far as it got
{
	std::vector<uint32_t> seen;
	std::vector<State> todo;
	Found found;
};

void meet(const Place& p, Walk& w, const State& q)
{
	int cx = (int)q.x >> 8, cy = (int)q.y >> 8;
	if (cx >= 0 && cy >= 0 && cx < p.w && cy < p.h) w.found.cells |= 1ull << (cy * p.w + cx);
	for (size_t i = 0; i < p.items.size(); i++)
	{
		const Placed& e = rom->placed[p.items[i]];
		if (std::fabs(e.x - q.x) <= 14 && e.y + 8 >= q.y - 34 && e.y - 16 <= q.y + 2) w.found.targets |= 1ull << (p.nodes.size() + i);
	}
	const Rect& k = p.gate.key;
	if (q.x >= k.x0 && q.x < k.x1 && q.y >= k.y0 && q.y < k.y1) w.found.targets |= 1ull << (p.targets() - 1);
}

// a place not seen yet goes on the list
void put(const Place& p, Walk& w, const State& q)
{
	int bw = p.w * 64 + 16, bh = p.h * 64 + 16, bx = ((int)std::floor(q.x) >> 2) + 8, by = ((int)std::floor(q.y) >> 2) + 8, v;
	if (bx < 0 || by < 0 || bx >= bw || by >= bh) return;
	if (q.f & ON_GROUND) v = 0;
	else if (q.f & BAT) v = 1;
	else if (q.f & DIVING) v = q.vx < 0 ? 2 : 3;	// (free in the ranges below: only a high jump is that fast)
	else
	{
		int r = q.vy < 0 ? std::max(0, (int)std::floor(q.vy) + 6) : q.vy < .4f ? 6 : q.vy < 1 ? 7 : q.vy < 3 ? 8 : 9;
		v = 2 + r * 3 + (q.f & RISING ? 2 : q.f & JUMPED ? 1 : 0);
		if (v == 32) v = 31;
	}
	if (w.seen.empty()) w.seen.assign((size_t)bw * bh, 0);
	uint32_t& word = w.seen[(size_t)by * bw + bx];
	if (word >> v & 1) return;
	word |= 1u << v;
	meet(p, w, q);
	w.todo.push_back(q);
}

// ---- all nodes with one set of souls ----------------------------------------------------------------------------

using Results = std::vector<std::array<Found, 2>>;		// of each node, its room's gate shut and open

// for a screen inside the room's rectangle: which half of it Soma is in, so which side it was entered from
int dirX(const State& q, int cx) { return q.x < cx * 256 + 128 ? 1 : -1; }
int dirY(const State& q, int cy) { return q.y < cy * 256 + 128 ? 1 : -1; }
int wayOf(const Place& p, int cx, int cy, const State& q)
{
	int best = -1, far = 1 << 30;
	for (size_t i = 0; i < p.ways.size(); i++)
	{
		const Exit& e = p.room->exits[p.ways[i].exit];
		if (e.cellX != cx || e.cellY != cy) continue;
		if (p.ways[i].dx * dirX(q, cx) < 0 || p.ways[i].dy * dirY(q, cy) < 0) continue;
		bool side = p.ways[i].dx;
		int at = (int)std::floor(side ? q.y : q.x) >> 3, d = at < p.ways[i].from ? p.ways[i].from - at : at >= p.ways[i].to ? at - p.ways[i].to + 1 : 0;
		if (d < far) far = d, best = (int)i;
	}
	return best;
}


// from every node wanted, until nothing new is found; a room left puts the state it is left in into the next
void walkAll(uint8_t souls, const std::vector<int>& from, Results& out)
{
	std::vector<char> wanted(nodes.size(), 0);
	for (int i : from) wanted[i] = 1;
	std::vector<std::array<Walk, 2>> walks(nodes.size());
	std::vector<int> queue;
	std::vector<char> queued(nodes.size(), 0);
	auto give = [&](int node, const State& q, bool left)
	{
		if (!wanted[node] || (left && !nodes[node].fed)) return;
		const Place& p = places[nodes[node].room];
		for (int open = p.gate.blocks.empty() ? 1 : 0; open < 2; open++) put(p, walks[node][open], q);
		if (!queued[node]) queued[node] = 1, queue.push_back(node);
	};
	for (size_t i = 0; i < nodes.size(); i++)
		for (const State& q : nodes[i].seeds) give((int)i, q, false);
	while (!queue.empty())
	{
		int node = queue.back();
		queue.pop_back(), queued[node] = 0;
		const Place& p = places[nodes[node].room];
		for (int open = 0; open < 2; open++)
		{
			Walk& w = walks[node][open];
			Mover m{ p, p.shape[open], souls };
			auto go = [&](const State& s, int dir, int act, int vertical)
			{
				State q = s;
				int frames = s.f & ON_GROUND ? 3 : 4, cx, cy;
				for (int i = 0; i < frames; i++)
				{
					if (!m.frame(q, dir, i ? act & (Mover::HOLD | Mover::GLIDE) : act, vertical)) return;
					if (m.out(q, cx, cy))
					{
						int way = wayOf(p, cx, cy, q);
						if (way < 0) return;
						w.found.targets |= 1ull << way;
						give(p.nodes[way], enter(p.room->exits[p.ways[way].exit], q), true);
						return;
					}
				}
				put(p, w, q);
			};
			while (!w.todo.empty())
			{
				State s = w.todo.back();
				w.todo.pop_back();
				for (size_t j = 0; j < p.jumps.size(); j++)
				{
					const Jump& u = p.jumps[j];
					if (s.x < u.in.x0 || s.x >= u.in.x1 || s.y < u.in.y0 || s.y >= u.in.y1) continue;
					w.found.targets |= 1ull << (p.ways.size() + j);
				}
				if (s.f & BAT)
				{
					for (int d = -1; d <= 1; d++)
						for (int e = -1; e <= 1; e++)
							if (d || e) go(s, d, 0, e);
					go(s, 0, Mover::BAT_KEY, 0);
					continue;
				}
				if (s.f & DIVING) { go(s, 0, 0, 0); continue; }
				bool high = souls & HIGH_JUMP, deep = p.shape[open].at((int)s.x, (int)s.y - 25) & WATER;
				for (int d = -1; d <= 1; d++)
				{
					if (s.f & ON_GROUND)
					{
						if (d) go(s, d, 0, 0);
						go(s, d, Mover::JUMP | Mover::HOLD, 0), go(s, d, Mover::DROP, 0);
						if (high) go(s, d, Mover::HIGH, 0);
						continue;
					}
					go(s, d, Mover::HOLD, 0);
					if (s.vy < -.3f && !(s.f & RISING)) go(s, d, 0, 0);
					if (((souls & DOUBLE_JUMP) && !(s.f & JUMPED)) || deep) go(s, d, Mover::JUMP | Mover::HOLD, 0);
					if ((souls & KICK) && (s.f & JUMPED) && d) go(s, d, Mover::DIVE, 0);
					if (guardian(souls) == FLYING_ARMOR && s.vy > 0) go(s, d, Mover::HOLD | Mover::GLIDE, 0);
					if (high && !(s.f & RISING)) go(s, d, Mover::HIGH | Mover::HOLD, 0);
				}
				if (guardian(souls) == GIANT_BAT) go(s, 0, Mover::BAT_KEY, 0);
			}
		}
	}
	out.assign(nodes.size(), {});
	for (size_t i = 0; i < nodes.size(); i++)
	{
		out[i] = { walks[i][0].found, walks[i][1].found };
		if (places[nodes[i].room].gate.blocks.empty()) out[i][0] = out[i][1];
	}
}

// ---- the graph --------------------------------------------------------------------------------------------------

[[noreturn]] void stop(const std::string& why)
{
	fprintf(stderr, "aria-rules: %s\n", why.c_str());
	exit(1);
}
std::string named(int room) { return std::string(areaName(rom->rooms[room].area)) + " " + std::to_string(rom->rooms[room].number); }
int roomOf(int area, int number)
{
	int r = rom->room(area, number);
	if (r < 0) stop("no room " + std::to_string(number) + " in area " + std::to_string(area));
	return r;
}

// the breakable blocks' collision, by their variant: offset, size, and whether it is a column, a row or all of it
struct Block { int dx, dy, w, h, mode; };
const Block BLOCKS[18] = {
	{ 0, 0, 32, 64, 1 }, { 0, 0, 32, 64, 2 }, { 0, 0, 32, 64, 1 }, { 0, 16, 80, 32, 3 }, { 0, 0, 32, 64, 2 }, { 0, 0, 32, 96, 2 },
	{ 32, 0, 64, 64, 1 }, { 32, 0, 64, 64, 1 }, { 0, -48, 32, 112, 0 }, { 0, 0, 32, 80, 1 }, { 0, 0, 96, 32, 3 }, { 0, -16, 80, 32, 4 },
	{ 0, 0, 32, 80, 2 }, { 0, 0, 80, 32, 3 }, { 0, 0, 32, 64, 2 }, { 0, -16, 32, 80, 1 }, { 0, 0, 80, 32, 3 }, { 0, 0, 32, 80, 1 },
};
void shut(Gate& g, int x, int y) { x &= ~15, y &= ~15; g.blocks.push_back({ x, y, x + 16, y + 16 }); }
void block(Gate& g, const Entity& e)
{
	if (e.p0 >= 18) stop("a breakable block of an unknown kind");
	const Block& b = BLOCKS[e.p0];
	int x = e.x + b.dx - (b.mode == 2 ? 16 : 0), y = e.y + b.dy;
	if (b.mode == 1 || b.mode == 2)
		for (int i = -b.h / 2; i < b.h / 2; i += 16) shut(g, x, y - i);
	else if (b.mode)
		for (int i = -b.w / 2; i < b.w / 2; i += 16) shut(g, x - i, y);
	else
		for (int i = -b.w / 2; i < b.w / 2; i += 16)
			for (int j = -b.h / 2; j < b.h / 2; j += 16) shut(g, x + i, y + j);
}

constexpr int FLAGS_FROM = 64;		// (an object's flag counts from the game's flag 64)
constexpr int BOSS_GRAHAM = 0, BOSS_JULIUS = 2, BOSS_CHAOS = 7;
constexpr int CHRONOMAGE = 40, CHAOS = 112, GALAMOTH = 5;	// (the last one the ability soul's number, from 0)

void gateOf(Place& p)
{
	Gate& g = p.gate;
	auto is = [&](char type, int value)
	{
		if (g.type && (g.type != type || g.value != value)) stop("two gates in " + named((int)(p.room - rom->rooms.data())));
		g.type = type, g.value = value;
	};
	for (const Entity& e : p.room->entities)
	{
		if (e.kind == ENT_ENEMY && e.id == CHRONOMAGE) is('A', GALAMOTH);	// (it stops the time and throws Soma out)
		if (e.kind == ENT_ENEMY && e.id == CHAOS) is('B', 1 << BOSS_CHAOS);			// (his rooms have no door)
		if (e.kind != ENT_OBJECT) continue;
		if ((e.id == OBJ_BOSS_DOOR || e.id == OBJ_ONE_WAY_BOSS_DOOR) && e.p0 == 1) is('B', 1 << e.p1);
		else if (e.id == OBJ_BARRIER_DOOR)
		{
			is('D', 1 << BOSS_GRAHAM | 1 << BOSS_JULIUS);
			for (int dy : { 8, 24, 40 }) shut(g, e.x, e.y - dy);
		}
		else if (e.id == OBJ_BREAKABLE_BLOCK && e.p1)
		{
			// which of the map's walls it is: the one between this room and a neighbour whose edge is the nearest
			int best = -1, far = 1 << 30, x = p.room->mapX * 256 + e.x, y = p.room->mapY * 256 + e.y;
			for (int i = 0; i < WALLS; i++)
			{
				const WallEdge& w = rom->walls[i];
				int wx = w.x * 256 + (w.left ? 0 : 128), wy = w.y * 256 + (w.left ? 128 : 0), d = std::abs(wx - x) + std::abs(wy - y);
				if (d < far) far = d, best = i;
			}
			if (far > 300) stop("no wall on the map for the block in " + named((int)(p.room - rom->rooms.data())));
			is('W', best);
			block(g, e);
		}
		else if (e.id == OBJ_CRUMBLING_WALL) is('F', FLAGS_FROM + e.p1), block(g, e);
		else if (e.id == OBJ_WRECKING_BALL) g.key = { e.x - 72, e.y + 32, e.x + 73, e.y + 160 };
		else if (e.id == OBJ_INPUT_CHALLENGE) g.key = { 48, 150, 81, 160 };
		else if (e.id == OBJ_FLOOR_SWITCH_GATE && e.p0 == 0) g.key = { e.x - 10, e.y - 12, e.x + 11, e.y + 2 };
		else if (e.id == OBJ_FLOOR_SWITCH_GATE)
		{
			is('F', FLAGS_FROM + e.p1);
			for (int dy : { 8, 24, 40 }) shut(g, e.x, e.y - dy);
		}
	}
}

void build()
{
	places.resize(rom->rooms.size());
	nodes.push_back({ -1, 0, roomOf(0, 0), { { 152, 653, 0, 0, 0, 0 } }, false });		// where a new game starts
	for (size_t i = 0; i < places.size(); i++)
	{
		Place& p = places[i];
		p.room = &rom->rooms[i], p.w = p.room->w, p.h = p.room->h;
		if (p.w * p.h > 64) stop("a room of over 64 screens");
		gateOf(p);
		for (size_t k = 0; k < rom->placed.size(); k++)
			if (rom->placed[k].room == (int)i) p.items.push_back((int)k);
		for (const Entity& e : p.room->entities)
		{
			if (e.kind != ENT_OBJECT) continue;
			if (e.id == 15) p.candles.push_back({ e.x, e.y });
			if (e.id == OBJ_TRIGGER_ZONE && e.p0 < 3) p.currents = CURRENTS[e.p0];
			// the portals ask for up in front of them; the vortex takes whoever is there
			if (e.id == OBJ_REALM_PORTAL) p.jumps.push_back({ { 0x60, 0x70, 0x81, 0xD0 }, e.p0 ? roomOf(5, 14) : roomOf(REALM, 32), 0x78, 0x80 });
			if (e.id == OBJ_REALM_VORTEX) p.jumps.push_back({ { e.x - 16, e.y - 32, e.x + 17, e.y + 33 }, roomOf(REALM, 20), 0x78, 0x9F });
		}
		if (!p.room->solid) continue;
		Collision c = rom->collision((int)i);
		int tw = p.w == 1 ? 30 : p.w * 32, th = p.h == 1 ? 26 : p.h * 32;
		auto own = [&](int x, int y)
		{
			if (x < 0 || y < 0 || x >= p.w || y >= p.h) return false;
			for (const Exit& e : p.room->exits) if (e.cellX == x && e.cellY == y) return false;
			return true;
		};
		for (size_t k = 0; k < p.room->exits.size(); k++)
		{
			const Exit& e = p.room->exits[k];
			if (e.cellX >= 0 && e.cellY >= 0 && e.cellX < p.w && e.cellY < p.h) p.inside.push_back(e.cellY * p.w + e.cellX);
			for (auto [dx, dy] : { std::pair{ -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } })
			{
				if (!own(e.cellX - dx, e.cellY - dy)) continue;
				// the tiles along the edge, just before it is crossed
				int a = (dx ? e.cellY : e.cellX) * 32, b = std::min(a + 32, dx ? p.h * 32 - 6 : tw), from = -1;
				int edge = dx > 0 ? std::min(tw, e.cellX * 32) - 1 : dx < 0 ? e.cellX * 32 + 32 : dy < 0 ? e.cellY * 32 + 32 : e.cellY * 32 - 1;
				if (dy < 0 && e.cellY < 0) edge = 6;
				if (dy > 0 && e.cellY >= p.h) edge = p.h == 1 ? th - 1 : th - 7;
				if (dx) a = std::max(a, 6);
				for (int t = a; t <= b; t++)
				{
					bool free = false;
					if (t < b)
					{
						uint8_t v = dx ? c.at(edge, t) : c.at(t, edge);
						free = v != TILE_BLOCK && !((v & TILE_SOLID) && !(v & TILE_SLOPE));
					}
					if (free && from < 0) from = t;
					if (free || from < 0) continue;
					if (t - from >= 2) p.ways.push_back({ (int)k, from, t, dx, dy });
					from = -1;
				}
			}
		}
		for (size_t k = 0; k < p.ways.size(); k++)
		{
			const Way& w = p.ways[k];
			const Exit& e = p.room->exits[w.exit];
			Node n{ (int)i, (int)k, e.room, {}, w.dy < 0 || (w.dx && w.to - w.from > 7) };
			// the least there can be of whoever comes through: standing at its foot, or falling
			if (w.dx)
			{
				bool outside = e.cellX < 0 || e.cellX >= p.w;
				float x = w.dx < 0 ? e.cellX * 256 + 255.f : outside ? (float)widthPx(p) : e.cellX * 256.f;
				int edge = w.dx < 0 ? e.cellX * 32 + 32 : std::min(tw, e.cellX * 32) - 1;
				bool floor = w.to * 8 < p.h * 256 - 48 || c.at(edge, w.to) & (TILE_SOLID | TILE_FLOOR);
				State q = enter(e, { x, w.to * 8 - 1.f, 0, 0, 0, ON_GROUND });
				if (!floor) q.f = JUMPED;
				n.seeds.push_back(q);
			}
			else
			{
				bool outside = e.cellY < 0 || e.cellY >= p.h;
				float y = w.dy < 0 ? (outside ? (float)0x2F : e.cellY * 256 + 255.f) : outside ? (p.h == 1 ? 209.f : p.h * 256 - 47.f) : e.cellY * 256.f;
				for (int t = w.from; t < w.to; t++)
					n.seeds.push_back(enter(e, { t * 8 + 4.f, y, 0, 0, 0, (uint8_t)(w.dy < 0 ? JUMPED : 0) }));	// (down: walked over an edge)
			}
			p.nodes.push_back((int)nodes.size());
			nodes.push_back(n);
		}
		for (size_t k = 0; k < p.jumps.size(); k++)
		{
			const Jump& u = p.jumps[k];
			p.nodes.push_back((int)nodes.size());
			nodes.push_back({ (int)i, (int)(p.ways.size() + k), u.room, { { (float)u.x, (float)u.y, 0, 0, 0, JUMPED } }, false });
		}
		if (p.targets() > 64) stop("more than 64 places to go to in " + named((int)i));
	}
	std::atomic<size_t> next{ 0 };
	std::vector<std::thread> crew;
	for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); t++)
		crew.emplace_back([&]
		{
			for (size_t i; (i = next++) < places.size();)
			{
				Place& p = places[i];
				Collision c;
				if (p.room->solid) c = rom->collision((int)i);
				else c.w = p.w * 32, c.h = p.h * 32, c.tiles.assign((size_t)c.w * c.h, 0);
				drawShape(p, c, true);
				if (!p.gate.blocks.empty()) drawShape(p, c, false);
			}
		});
	for (auto& t : crew) t.join();
}

// ---- which sets each way needs ----------------------------------------------------------------------------------

std::map<uint8_t, Results> tried;

Found under(int node, int open, uint8_t souls)		// what the sets within this one, tried so far, lead to
{
	Found f;
	for (const auto& [s, r] : tried)
		if (within(s, souls)) f.add(r[node][open]);
	return f;
}

void tryAll()
{
	std::vector<uint8_t> all;
	for (int a = 0; a < 16; a++)
		for (int g = 0; g < 4; g++)
			for (int e = 0; e < 3; e++) all.push_back(set(a, g, e));
	std::map<uint8_t, Results> most;	// of the nine largest: nothing smaller is asked for more than they have
	std::vector<std::vector<int>> into(nodes.size());	// the nodes of the rooms a node is left from
	for (size_t i = 1; i < nodes.size(); i++)
		for (size_t k = 0; k < nodes.size(); k++)
			if (nodes[k].room == nodes[i].from) into[i].push_back((int)k);
	auto run = [&](std::vector<uint8_t> sets, auto wantedBy, auto keep)
	{
		// a job is one node with one set, or all those of a set that hand each other the speed they are left with
		struct Job { size_t set; std::vector<int> nodes; };
		std::vector<Results> got(sets.size(), Results(nodes.size()));
		std::vector<Job> jobs, single;
		for (size_t i = 0; i < sets.size(); i++)
		{
			std::vector<char> wanted = wantedBy(sets[i]), joined(nodes.size(), 0);
			for (size_t k = 0; k < nodes.size(); k++)
				if (wanted[k] && nodes[k].fed)
				{
					joined[k] = 1;
					for (int from : into[k]) joined[from] = 1;
				}
			Job all{ i, {} };
			for (size_t k = 0; k < nodes.size(); k++)
				if (joined[k]) all.nodes.push_back((int)k);
				else if (wanted[k]) single.push_back({ i, { (int)k } });
			if (!all.nodes.empty()) jobs.push_back(all);
		}
		// the larger ones first, so that none is left to run alone at the end
		std::stable_sort(jobs.begin(), jobs.end(), [&](const Job& a, const Job& b) { return a.nodes.size() > b.nodes.size(); });
		jobs.insert(jobs.end(), single.begin(), single.end());
		std::atomic<size_t> next{ 0 };
		std::vector<std::thread> crew;
		for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); t++)
			crew.emplace_back([&]
			{
				for (size_t i; (i = next++) < jobs.size();)
				{
					Results r;
					walkAll(sets[jobs[i].set], jobs[i].nodes, r);
					for (int k : jobs[i].nodes) got[jobs[i].set][k] = r[k];
				}
			});
		for (auto& t : crew) t.join();
		for (size_t i = 0; i < sets.size(); i++) keep(sets[i], std::move(got[i]));
	};
	std::vector<char> everyNode(nodes.size(), 1);
	std::vector<uint8_t> top;
	for (uint8_t s : all) if ((s & 15) == 15 && guardian(s)) top.push_back(s);
	run(top, [&](uint8_t) { return everyNode; }, [&](uint8_t s, Results r) { most[s] = std::move(r); });
	// by how many of the four abilities: all of them (what the most is), none, one, three, two, so that what each set
	// has to be walked for is closed in from below, by the sets within it, and from above, by those with one more
	for (int size : { 4, 0, 1, 3, 2 })
		for (int others = 0; others <= 2; others++)
		{
			std::vector<uint8_t> sets;
			for (uint8_t s : all)
				if (__builtin_popcount(s & 15) == size && sizeOf(s) == size + others && !most.count(s)) sets.push_back(s);
			auto wantedBy = [&](uint8_t s)
			{
				std::vector<char> w = everyNode;
				std::vector<int> larger;		// the abilities with one more whose sets are all tried, or all four
				for (int x = 1; x < 16; x <<= 1)
					if (!(s & x) && tried.count((uint8_t)((s & 15) | x))) larger.push_back((s & 15) | x);
				if (larger.empty()) larger.push_back(15);
				for (size_t i = 0; i < nodes.size(); i++)
				{
					w[i] = 0;
					for (int open = 0; open < 2; open++)
					{
						Found bound{ ~0ull, ~0ull };
						for (int a : larger)
						{
							Found f;
							for (const auto& [t, r] : a == 15 ? most : tried)
								if ((t & 15) == a && within(s, t)) f.add(r[i][open]);
							f.add(under((int)i, open, (uint8_t)((s & 0xF0) | a)));
							bound.targets &= f.targets, bound.cells &= f.cells;
						}
						if (!under((int)i, open, s).covers(bound)) w[i] = 1;
					}
				}
				return w;
			};
			size_t asked = 0;
			if (!sets.empty())
				run(sets, [&](uint8_t s) { auto w = wantedBy(s); asked += std::count(w.begin(), w.end(), 1); return w; },
					[&](uint8_t s, Results r) { tried[s] = std::move(r); });
			if (size == 4 && others == 2) for (const auto& [s, r] : most) tried[s] = r;
			fprintf(stderr, "%d abilities, %d others: %zu sets, %zu nodes walked from\n", size, others, sets.size(), asked);
		}
}

// a way from a node: to a target of its room (Place::nodes, then Place::items, then the gate's key), or a cell of it
using Sets = std::vector<uint8_t>;		// the smallest ones that do, any of them is enough
struct Ways { std::map<int, Sets> targets[2], cells[2]; };		// with the room's gate shut (or none), and what only its being open adds
std::vector<Ways> ways;

void smallest(Sets& s)
{
	std::sort(s.begin(), s.end(), [](uint8_t a, uint8_t b) { return sizeOf(a) != sizeOf(b) ? sizeOf(a) < sizeOf(b) : a < b; });
	Sets out;
	for (uint8_t a : s)
		if (std::none_of(out.begin(), out.end(), [&](uint8_t b) { return within(b, a); })) out.push_back(a);
	s = out;
}
void collect()
{
	ways.assign(nodes.size(), {});
	for (size_t i = 0; i < nodes.size(); i++)
	{
		const Place& p = places[nodes[i].room];
		for (int open = 0; open < 2; open++)
		{
			if (open && p.gate.blocks.empty()) break;		// (both the same)
			for (const auto& [s, r] : tried)
			{
				const Found& f = r[i][p.gate.blocks.empty() ? 1 : open];
				for (int k = 0; k < 64; k++)
				{
					if (f.targets >> k & 1) ways[i].targets[open][k].push_back(s);
					if (f.cells >> k & 1) ways[i].cells[open][k].push_back(s);
				}
			}
			for (auto* m : { &ways[i].targets[open], &ways[i].cells[open] })
				for (auto& [k, s] : *m) smallest(s);
		}
		// of the open gate's, only what the shut one didn't have
		auto rest = [](std::map<int, Sets>& open, const std::map<int, Sets>& shut)
		{
			for (auto it = open.begin(); it != open.end();)
			{
				auto o = shut.find(it->first);
				Sets& s = it->second;
				if (o != shut.end())
					s.erase(std::remove_if(s.begin(), s.end(), [&](uint8_t a) { return std::any_of(o->second.begin(), o->second.end(), [&](uint8_t b) { return within(b, a); }); }), s.end());
				it = s.empty() ? open.erase(it) : std::next(it);
			}
		};
		rest(ways[i].targets[1], ways[i].targets[0]), rest(ways[i].cells[1], ways[i].cells[0]);
	}
}

// ---- a save's reach, as the companion works it out ---------------------------------------------------------------

struct Player
{
	int abilities = 0;						// the ability souls, bit n the one numbered n (0 the backdash, 5 Galamoth)
	int guardians = 0, enchanteds = 0;		// bit n: the soul numbered n
	unsigned bosses = 0;
	std::set<int> flags;
	bool charge = true;						// (one of Devil, Curly and Manticore: common enemies' souls, so taken as owned here)
	bool can(uint8_t s) const
	{
		bool g = guardian(s) == CHARGE ? charge : !guardian(s) || guardians >> (guardian(s) - 1) & 1;
		return !((s & 15) & ~(abilities >> 1)) && g && (!enchanted(s) || enchanteds >> (enchanted(s) - 1) & 1);
	}
	bool can(const Sets& s) const { return std::any_of(s.begin(), s.end(), [&](uint8_t a) { return can(a); }); }
};
struct Reached { std::vector<char> nodes; std::set<int> items; std::vector<uint64_t> cells; std::set<int> bosses; };

Reached reach(const Player& who)
{
	Reached r;
	r.nodes.assign(nodes.size(), 0), r.cells.assign(places.size(), 0);
	std::vector<char> key(places.size(), 0);
	r.nodes[0] = 1;
	for (bool more = true; more;)
	{
		more = false;
		for (size_t i = 0; i < nodes.size(); i++)
		{
			if (!r.nodes[i]) continue;
			const Place& p = places[nodes[i].room];
			const Gate& g = p.gate;
			// (whoever comes in sees the room, whatever it holds them with)
			if (g.whole())
				for (const auto& [k, s] : ways[i].cells[0])
					if (!(r.cells[nodes[i].room] >> k & 1) && who.can(s)) r.cells[nodes[i].room] |= 1ull << k, more = true;
			if (g.type == 'B' && !(who.bosses & g.value)) { r.bosses.insert(g.value); continue; }
			if (g.type == 'A' && !(who.abilities >> g.value & 1)) continue;
			bool open = g.type == 'W' || (g.type == 'D' && (who.bosses & g.value)) || (g.type == 'F' && (key[nodes[i].room] || who.flags.count(g.value)));
			for (int o = 0; o <= (open ? 1 : 0); o++)
			{
				for (const auto& [k, s] : ways[i].cells[o])
					if (!(r.cells[nodes[i].room] >> k & 1) && who.can(s)) r.cells[nodes[i].room] |= 1ull << k, more = true;
				for (const auto& [k, s] : ways[i].targets[o])
				{
					if (!who.can(s)) continue;
					if (k < (int)p.nodes.size()) { if (!r.nodes[p.nodes[k]]) r.nodes[p.nodes[k]] = 1, more = true; }
					else if (k < p.targets() - 1) { if (r.items.insert(p.items[k - p.nodes.size()]).second) more = true; }
					else if (!key[nodes[i].room]) key[nodes[i].room] = 1, more = true;
				}
			}
		}
	}
	return r;
}

// ---- the corrections (aria-fixes.txt) ----------------------------------------------------------------------------

std::string trimmed(std::string s)
{
	while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
	size_t i = 0;
	while (i < s.size() && isspace((unsigned char)s[i])) i++;
	return s.substr(i);
}
int roomNamed(const std::string& s)		// "Castle Corridor 25"
{
	size_t sp = s.rfind(' ');
	if (sp != std::string::npos)
		for (int a = 0; a < AREAS; a++)
			if (s.substr(0, sp) == areaName(a)) return roomOf(a, atoi(s.c_str() + sp + 1));
	stop("aria-fixes.txt: no room \"" + s + "\"");
}
uint8_t setNamed(const std::string& s)	// "undine+charge", "-" for none
{
	static const char* const ABILITY[] = { "slide", "double-jump", "kick", "high-jump" };
	static const char* const GUARDIAN[] = { "", "flying-armor", "giant-bat", "black-panther", "charge" };
	static const char* const ENCHANTED[] = { "", "undine", "skula" };
	int a = 0, g = 0, e = 0;
	std::istringstream in(s);
	for (std::string w; s != "-" && std::getline(in, w, '+');)
	{
		bool ok = false;
		for (int i = 0; i < 4; i++) if (w == ABILITY[i]) a |= 1 << i, ok = true;
		for (int i = 1; i < 5; i++) if (w == GUARDIAN[i] && !g) g = i, ok = true;
		for (int i = 1; i < 3; i++) if (w == ENCHANTED[i] && !e) e = i, ok = true;
		if (!ok) stop("aria-fixes.txt: can't have \"" + w + "\" in \"" + s + "\"");
	}
	return set(a, g, e);
}

// each line: what | room | entrance | target | needs | why; how many there were. One that finds nothing to correct is
// an error, so a stale one is noticed
int correct(const std::string& path)
{
	std::ifstream in(path);
	if (!in) stop("can't read " + path);
	int n = 0;
	for (std::string l; std::getline(in, l);)
	{
		if (l.empty() || l[0] == '#') continue;
		std::vector<std::string> f;
		std::istringstream s(l);
		for (std::string w; std::getline(s, w, '|');) f.push_back(trimmed(w));
		if (f.size() != 6 || f[5].empty()) stop("aria-fixes.txt: six parts with a | between them, not: " + l);
		int room = roomNamed(f[1]), from = f[2] == "any" ? -1 : f[2].rfind("from ", 0) == 0 ? roomNamed(f[2].substr(5)) : -2;
		const Place& p = places[room];
		std::vector<int> targets;
		if (f[3].rfind("exit ", 0) == 0)
		{
			int to = roomNamed(f[3].substr(5));
			for (size_t k = 0; k < p.nodes.size(); k++) if (nodes[p.nodes[k]].room == to) targets.push_back((int)k);
		}
		else if (f[3].rfind("item ", 0) == 0)
			for (size_t k = 0; k < p.items.size(); k++)
				if (rom->placed[p.items[k]].flag == atoi(f[3].c_str() + 5)) targets.push_back((int)(p.nodes.size() + k));
		int done = 0;
		for (size_t i = 0; i < nodes.size(); i++)
		{
			if (nodes[i].room != room || (from != -1 && nodes[i].from != from)) continue;
			for (int k : targets)
			{
				if (f[0] == "allow") ways[i].targets[0][k].push_back(setNamed(f[4])), smallest(ways[i].targets[0][k]);
				else if (f[0] == "need") ways[i].targets[0][k] = { setNamed(f[4]) }, ways[i].targets[1].erase(k);
				else if (f[0] == "deny") ways[i].targets[0].erase(k), ways[i].targets[1].erase(k);
				else stop("aria-fixes.txt: allow, need or deny, not " + f[0]);
				done++;
			}
		}
		if (!done) stop("aria-fixes.txt: nothing to correct for: " + l);
		n++;
	}
	return n;
}

// ---- the rules file ----------------------------------------------------------------------------------------------

std::string sha1Of(const std::string& path)
{
	std::ifstream in(path, std::ios::binary);
	if (!in) stop("can't read " + path);
	std::string s{ std::istreambuf_iterator<char>(in), {} };
	return banana::nds::nitro::sha1Hex((const uint8_t*)s.data(), s.size());
}

// sources: the tool, rom.cpp and the corrections, whose hashes tell later whether the file was made by them
std::string written(const std::string& romSha1, const std::vector<std::string>& sources, int fixes)
{
	std::ostringstream o;
	o << "# made by kiwami/tools/aria-rules.sh, not by hand (a wrong rule: kiwami/tools/aria-fixes.txt). Read by\n"
		"# ui/src/kiwami/aria/rules.cpp, which says what the lines mean\n";
	o << "aria-rules 1\nrom " << romSha1 << "\nmade";
	for (const std::string& s : sources) o << ' ' << sha1Of(s);
	o << "\nfixes " << fixes << "\n";
	for (size_t i = 0; i < places.size(); i++)
		if (places[i].gate.type) o << "gate " << i << ' ' << places[i].gate.type << ' ' << places[i].gate.value << "\n";
	for (size_t i = 0; i < nodes.size(); i++)
	{
		const Node& n = nodes[i];
		const Place& p = places[n.room];
		int exit = 0;
		if (n.from >= 0)
		{
			const Place& f = places[n.from];
			exit = n.way < (int)f.ways.size() ? f.ways[n.way].exit : (int)(f.room->exits.size() + n.way - f.ways.size());
		}
		o << "way " << n.from << ' ' << exit << ' ' << n.room;
		for (int open = 0; open < 2; open++)
			for (const auto& [k, sets] : ways[i].targets[open])
			{
				o << ' ' << (open ? "+" : "");
				if (k < (int)p.nodes.size()) o << 'w' << p.nodes[k];
				else if (k < p.targets() - 1) o << 'i' << rom->placed[p.items[k - p.nodes.size()]].flag;
				else o << 'k';
				if (sets[0]) o << ':';
				char hex[3];
				for (uint8_t s : sets) if (s) snprintf(hex, sizeof hex, "%02x", s), o << hex;
			}
		o << "\n";
	}
	return o.str();
}

// ---- held against two saves and a new game -----------------------------------------------------------------------

std::string itemNamed(int i)
{
	const Placed& e = rom->placed[i];
	std::string n = e.isSoul ? rom->souls[Rom::soulIndex((SoulKind)e.kind, e.index)].name : e.kind == GOLD ? "gold" : rom->item(e.kind, e.index)->name;
	return n + " (item " + std::to_string(e.flag) + ", " + named(e.room) + ")";
}

// a save's progress (kiwami/tests/aria/save-facts.py): how many of its visited cells and items are reached
bool holds(const std::string& path, int atLeast)
{
	std::ifstream in(path);
	if (!in) stop("can't read " + path);
	Player who;
	std::set<int> taken;
	std::vector<uint64_t> rows(MAP_H, 0);
	for (std::string l; std::getline(in, l);)
	{
		std::istringstream s(l);
		std::string w;
		int x;
		s >> w;
		if (w == "bosses") s >> std::hex >> who.bosses;
		else if (w == "flags") while (s >> x) who.flags.insert(x);
		else if (w == "taken") while (s >> x) taken.insert(x);
		else if (w == "row" && s >> x >> w) rows[x] = strtoull(w.c_str(), nullptr, 16);
		else if (w == "souls")
		{
			while (s >> x)
			{
				if (x >= Rom::soulIndex(ABILITY, 0)) who.abilities |= 1 << (x - Rom::soulIndex(ABILITY, 0));
				else if (x >= Rom::soulIndex(ENCHANTED, 0)) { if (x - Rom::soulIndex(ENCHANTED, 0) < 2) who.enchanteds |= 1 << (x - Rom::soulIndex(ENCHANTED, 0)); }
				else if (x >= Rom::soulIndex(GUARDIAN, 0) && x - Rom::soulIndex(GUARDIAN, 0) < 3) who.guardians |= 1 << (x - Rom::soulIndex(GUARDIAN, 0));
			}
		}
	}
	Reached r = reach(who);
	std::vector<uint64_t> found(MAP_H, 0);
	for (size_t i = 0; i < places.size(); i++)
		for (int k = 0; k < places[i].w * places[i].h; k++)
			if (r.cells[i] >> k & 1) found[places[i].room->mapY + k / places[i].w] |= 1ull << (places[i].room->mapX + k % places[i].w);
	int all = 0, got = 0;
	for (int y = 0; y < MAP_H; y++)
		for (int x = 0; x < MAP_W; x++)
		{
			if (!(rows[y] >> x & 1)) continue;
			all++;
			if (found[y] >> x & 1) got++;
			else printf("  not reached: %s, cell %d, %d\n", rom->cell(x, y).room < 0 ? "?" : named(rom->cell(x, y).room).c_str(), x, y);
		}
	int items = 0, missed = 0;
	for (size_t i = 0; i < rom->placed.size(); i++)
	{
		if (!taken.count(rom->placed[i].flag)) continue;
		items++;
		if (!r.items.count((int)i)) missed++, printf("  not reached: %s\n", itemNamed((int)i).c_str());
	}
	printf("%s: %d of %d visited cells (at least %d), %d of %d picked items\n", path.substr(path.rfind('/') + 1).c_str(), got, all, atLeast, items - missed, items);
	return got >= atLeast && !missed;
}

// from a new game, picking up what is reached and beating whoever is met, until there is nothing new
bool newGame()
{
	// the order the souls that open the castle are found in: flags of the items they are
	const std::vector<std::set<int>> ORDER = { { 1 }, { 2 }, { 3 }, { 4 }, { 6 }, { 7 }, { 8, 9 }, { 5 }, { 10 } };
	Player who;
	std::set<int> had;
	std::vector<std::set<int>> order;
	Reached r;
	for (bool more = true; more;)
	{
		more = false;
		r = reach(who);
		std::set<int> now;
		for (int i : r.items)
		{
			const Placed& e = rom->placed[i];
			if (!e.isSoul || !had.insert(i).second) continue;
			(e.kind == ABILITY ? who.abilities : e.kind == GUARDIAN ? who.guardians : who.enchanteds) |= 1 << e.index;
			now.insert(e.flag), more = true;
			printf("  %zu: %s\n", order.size() + 1, itemNamed(i).c_str());
		}
		if (!now.empty()) order.push_back(now);
		for (int b : r.bosses) who.bosses |= b, more = true;
	}
	for (size_t i = 0; i < rom->placed.size(); i++)
		if (!r.items.count((int)i)) printf("  never reached: %s\n", itemNamed((int)i).c_str());
	printf("a new game: the souls %s, %zu of %zu items\n", order == ORDER ? "in the game's order" : "in ANOTHER ORDER than the game's", r.items.size(), rom->placed.size());
	return order == ORDER && r.items.size() == rom->placed.size();
}
}

int main(int argc, char** argv)
{
	if (argc != 6)
	{
		fprintf(stderr, "usage: aria-rules <rom> <rules.txt to write> <rom.cpp> <aria-fixes.txt> <the saves' progress files' folder>\n"
			"  (run it with kiwami/tools/aria-rules.sh)\n");
		return 2;
	}
	std::string why, sha1;
	auto bytes = std::make_shared<const std::vector<uint8_t>>(readRom(argv[1]));
	if (bytes->empty()) stop(std::string("can't read ") + argv[1]);
	if (!isUsa(*bytes, &sha1)) stop("not the USA release of Aria of Sorrow (its SHA-1 is " + sha1 + ")");
	rom = Rom::load(bytes, &why);
	if (!rom) stop(why);
	build();
	tryAll();
	collect();
	int fixes = correct(argv[4]);
	std::ofstream out(argv[2], std::ios::binary);
	out << written(sha1, { SOURCE, argv[3], argv[4] }, fixes);
	if (!out.flush()) stop(std::string("can't write ") + argv[2]);
	std::string dir = argv[5];
	bool ok = newGame();
	ok &= holds(dir + "/progress-49.txt", 415);
	ok &= holds(dir + "/progress-99.txt", 841);
	return ok ? 0 : 1;
}
