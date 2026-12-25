// banana-ui (kiwami): Castlevania: Aria of Sorrow's tables, from the player's ROM (rom.h). The addresses and layouts are
// the USA release's, from the MIT decompilation NOTICE names.
#include "rom.h"
#include <algorithm>
#include <cstdio>
#include <map>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr uint32_t BASE = 0x08000000;
		constexpr uint32_t ENEMY_TABLE = 0x080E9644, ENEMY_SIZE = 0x24;
		constexpr uint32_t MAP_CELLS = 0x08116650, MAP_EDGES = 0x08117DD0, MAP_WALLS = 0x081183B0;
		constexpr uint32_t AREA_LIST_POINTER = 0x08001990;	// (in the code that looks a room up)
		constexpr uint32_t TEXTS = 0x08506B38;		// a pointer for each text, English first
		constexpr uint32_t CONSUMABLE_TABLE = 0x08505B3C, WEAPON_TABLE = 0x08505D3C, ARMOR_TABLE = 0x085063B0;
		constexpr uint32_t BULLET_TABLE = 0x080E1598, GUARDIAN_TABLE = 0x080E192C;
		constexpr int TEXT_ITEMS = 0x5B, TEXT_ITEMS_ABOUT = 0x15C, TEXT_ENEMIES = 0x25D;
		constexpr int TEXT_SOULS[SOUL_KINDS] = { 0xE3, 0x11B, 0x133, 0x156 };
		constexpr int TEXT_SOULS_ABOUT[SOUL_KINDS] = { 0x1E4, 0x21C, 0x234, 0x257 };
		constexpr int ITEMS = CONSUMABLES + WEAPONS + ARMORS + ACCESSORIES;
		constexpr uint16_t CELL_EMPTY = 0xFFFF, CELL_SAVE = 0x8000, CELL_WARP = 0x4000;
		constexpr int MAX_ROOMS = 64, MAX_ENTITIES = 64, MAX_EXITS = 32, MAX_SCREENS = 32, MAX_TEXT = 400;	// (a room's number has 6 bits)

		// the ROM by the game's addresses; the first read outside it is kept (bad), and reads 0
		struct Bytes
		{
			const std::vector<uint8_t>& d;
			uint32_t bad = 0;
			bool in(uint32_t a, uint32_t n = 1) const { return a >= BASE && (uint64_t)(a - BASE) + n <= d.size(); }
			uint32_t get(uint32_t a, int n)
			{
				if (!in(a, (uint32_t)n)) { if (!bad) bad = a ? a : 1; return 0; }
				uint32_t v = 0;
				for (int i = 0; i < n; i++) v |= (uint32_t)d[a - BASE + (uint32_t)i] << (8 * i);
				return v;
			}
			uint8_t u8(uint32_t a) { return (uint8_t)get(a, 1); }
			int8_t s8(uint32_t a) { return (int8_t)get(a, 1); }
			uint16_t u16(uint32_t a) { return (uint16_t)get(a, 2); }
			int16_t s16(uint32_t a) { return (int16_t)get(a, 2); }
			uint32_t u32(uint32_t a) { return get(a, 4); }
		};

		// a text of the game's, on one line: its line break is a space, and its button pictures are the jobs of the
		// buttons (which the player can move)
		std::string text(Bytes& b, int id)
		{
			uint32_t p = b.u32(TEXTS + 4 * (uint32_t)id) + 2;	// (past its two-byte header)
			std::string s;
			for (int i = 0; i < MAX_TEXT; i++, p++)
			{
				const uint8_t c = b.u8(p);
				if (b.bad || c == 0x0A) break;
				if (c == 6) { if (!s.empty() && s.back() != ' ') s += ' '; }
				else if (c == 0x0B) s += "Attack";
				else if (c == 0x0C) s += "Jump";
				else if (c == 0x0D) s += "Ability";
				else if (c == 0x0E) s += "Guardian";
				else if (c == 0x0F) s += "Up";
				else if (c == 0x10) s += "Down";
				else if (c >= 0x20 && c < 0x7F) s += (char)c;
			}
			while (!s.empty() && s.back() == ' ') s.pop_back();
			return s;
		}

		bool unpackLz77(Bytes& b, uint32_t a, std::vector<uint8_t>& out, size_t max)
		{
			out.clear();
			if (b.u8(a) != 0x10) return false;
			const size_t n = b.u32(a) >> 8;
			if (!n || n > max) return false;
			out.reserve(n);
			for (uint32_t p = a + 4; out.size() < n && !b.bad;)
			{
				const uint8_t flags = b.u8(p++);
				for (int bit = 0; bit < 8 && out.size() < n && !b.bad; bit++)
				{
					if (!(flags & (0x80 >> bit))) { out.push_back(b.u8(p++)); continue; }
					const int v = b.u8(p) << 8 | b.u8(p + 1);
					p += 2;
					const size_t back = (size_t)(v & 0xFFF) + 1;
					if (back > out.size()) return false;
					for (int len = (v >> 12) + 3; len > 0 && out.size() < n; len--) out.push_back(out[out.size() - back]);
				}
			}
			return !b.bad;
		}
	}

	const char* areaName(int a)
	{
		static const char* const N[AREAS] = { "Castle Corridor", "Chapel", "Study", "Dance Hall", "Inner Quarters", "Floating Garden",
			"Clock Tower", "Underground Reservoir", "The Arena", "Top Floor", "Forbidden Area", "Chaotic Realm" };
		return a >= 0 && a < AREAS ? N[a] : "";
	}

	int goldAmount(int i)
	{
		static const int N[] = { 1, 10, 50, 100, 500, 1000, 2000 };
		return i >= 0 && i < (int)(sizeof N / sizeof *N) ? N[i] : 0;
	}

	int Rom::room(int area, int number) const
	{
		for (size_t i = 0; i < rooms.size(); i++) if (rooms[i].area == area && rooms[i].number == number) return (int)i;
		return -1;
	}

	int Rom::soulIndex(SoulKind k, int number)
	{
		if (k >= SOUL_KINDS || number < 0 || number >= SOULS_OF[k]) return -1;
		for (int i = 0; i < k; i++) number += SOULS_OF[i];
		return number;
	}

	const Item* Rom::item(uint8_t kind, int index) const
	{
		if (kind < CONSUMABLE || kind > ARMOR) return nullptr;
		const auto& t = items[kind - CONSUMABLE];
		return index >= 0 && index < (int)t.size() ? &t[(size_t)index] : nullptr;
	}

	ItemKind Rom::kindByNumber(int n) { return n < CONSUMABLES ? CONSUMABLE : n < CONSUMABLES + WEAPONS ? WEAPON : ARMOR; }

	const Item* Rom::itemByNumber(int n) const
	{
		if (n < 0 || n >= ITEMS) return nullptr;
		const ItemKind k = kindByNumber(n);
		return item(k, k == CONSUMABLE ? n : k == WEAPON ? n - CONSUMABLES : n - CONSUMABLES - WEAPONS);
	}

	std::shared_ptr<const Rom> Rom::load(std::shared_ptr<const std::vector<uint8_t>> bytes, std::string* why)
	{
		auto no = [&](const std::string& w) { if (why) *why = w; return std::shared_ptr<const Rom>(); };
		auto at = [](const char* what, uint32_t a) { char b[96]; snprintf(b, sizeof b, "%s at 0x%08X", what, a); return std::string(b); };
		if (!bytes || bytes->empty()) return no("no ROM");
		Bytes b{ *bytes };
		auto r = std::make_shared<Rom>();
		r->data = bytes;

		// the rooms: a list of pointers for each area, one after the other, the lists' own list after the last
		const uint32_t areas = b.u32(AREA_LIST_POINTER);
		std::array<uint32_t, AREAS> lists{};
		for (int a = 0; a < AREAS; a++) lists[(size_t)a] = b.u32(areas + 4 * (uint32_t)a);
		if (b.bad) return no(at("no list of rooms", b.bad));
		std::map<uint32_t, int> byAddress;
		std::vector<uint32_t> addresses;
		for (int a = 0; a < AREAS; a++)
		{
			uint32_t end = areas;
			for (uint32_t l : lists) if (l > lists[(size_t)a] && l < end) end = l;
			for (int n = 0; n < MAX_ROOMS && lists[(size_t)a] + 4 * (uint32_t)n < end; n++)
			{
				const uint32_t p = b.u32(lists[(size_t)a] + 4 * (uint32_t)n);
				if (!b.in(p, 36)) break;
				Room m;
				m.area = (uint8_t)a;
				m.number = (uint8_t)n;
				byAddress.emplace(p, (int)r->rooms.size());
				addresses.push_back(p);
				r->rooms.push_back(std::move(m));
			}
		}
		if (r->rooms.empty()) return no("no rooms");
		for (size_t i = 0; i < r->rooms.size(); i++)
		{
			Room& m = r->rooms[i];
			const uint32_t p = addresses[i];
			const uint32_t layers = b.u32(p + 8), entities = b.u32(p + 20), exits = b.u32(p + 24);
			const int nExits = b.u16(p + 28);
			const uint16_t map = b.u16(p + 34);
			m.mapX = map & 127;
			m.mapY = map >> 7 & 127;
			// the first layer with a collision map gives the room's size
			for (uint32_t k = 0; k < 4 && b.in(layers + 12 * k, 12); k++)
			{
				const uint32_t d = b.u32(layers + 12 * k + 8);
				if (!b.in(d, 16) || !b.in(b.u32(d + 8))) continue;
				const int w = b.u8(d), h = b.u8(d + 1);
				if (!w || w >= MAX_SCREENS) continue;
				if (!h || h >= MAX_SCREENS) return no(at("a room of no size", d));
				m.w = (uint8_t)w;
				m.h = (uint8_t)h;
				m.solid = true;
				m.layer = d;
				break;
			}
			if (entities)
			{
				uint32_t e = entities;
				for (int n = 0; b.s16(e) != 0x7FFF; n++, e += 12)
				{
					if (b.bad || n >= MAX_ENTITIES) return no(at("a room's list without an end", entities));
					m.entities.push_back({ b.s16(e), b.s16(e + 2), b.u8(e + 5), b.u8(e + 6), b.u8(e + 7), b.u16(e + 8), b.u16(e + 10) });
				}
			}
			if (nExits > MAX_EXITS) return no(at("a room with too many exits", p));
			for (int n = 0; n < nExits; n++)
			{
				const uint32_t e = exits + 16 * (uint32_t)n;
				const auto to = byAddress.find(b.u32(e));
				if (to == byAddress.end()) return no(at("an exit to no room", b.bad ? b.bad : e));
				m.exits.push_back({ to->second, b.s8(e + 4), b.s8(e + 5), b.s16(e + 6), b.u16(e + 10), b.u16(e + 12) });
			}
			if (b.bad) return no(at("a room outside the ROM", b.bad));
		}

		// the castle map
		r->cells.resize((size_t)MAP_W * MAP_H);
		for (int i = 0; i < MAP_W * MAP_H; i++)
		{
			Cell& c = r->cells[(size_t)i];
			const uint16_t v = b.u16(MAP_CELLS + 2 * (uint32_t)i);
			const uint8_t e = b.u8(MAP_EDGES + (uint32_t)i / 2) >> (i & 1 ? 0 : 4) & 15;	// (the even column's is the high half)
			c.top = (Edge)(e >> 2);
			c.left = (Edge)(e & 3);
			if (v == CELL_EMPTY) continue;
			c.room = (int16_t)r->room(v >> 6 & 15, v & 63);
			if (c.room < 0) return no("a map cell of no room");
			c.save = v & CELL_SAVE;
			c.warp = v & CELL_WARP;
		}
		for (int i = 0; i < WALLS; i++)	// (a left edge's row is written as its negative)
		{
			const int8_t x = b.s8(MAP_WALLS + 2 * (uint32_t)i), y = b.s8(MAP_WALLS + 2 * (uint32_t)i + 1);
			WallEdge& w = r->walls[(size_t)i];
			w = { x, (int8_t)(y < 0 ? -y : y), y < 0 };
			if (w.x < 0 || w.x >= MAP_W || w.y >= MAP_H) return no("a breakable wall off the map");
		}
		if (b.bad) return no(at("the map outside the ROM", b.bad));

		// the items, whose texts are in the order of their numbers
		auto stats = [&](Item& it, uint32_t a)
		{
			it.attack = b.u8(a + 10);
			it.defense = b.u8(a + 11);
			for (uint32_t k = 0; k < 4; k++) it.stats[k] = b.s8(a + 12 + k);
		};
		for (int n = 0; n < ITEMS; n++)
		{
			const ItemKind k = kindByNumber(n);
			const int i = k == CONSUMABLE ? n : k == WEAPON ? n - CONSUMABLES : n - CONSUMABLES - WEAPONS;
			const uint32_t a = k == CONSUMABLE ? CONSUMABLE_TABLE + 0x10 * (uint32_t)i : k == WEAPON ? WEAPON_TABLE + 0x1C * (uint32_t)i : ARMOR_TABLE + 0x14 * (uint32_t)i;
			if (b.u16(a) != n) return no(at("an item out of order", a));
			Item it;
			it.name = text(b, TEXT_ITEMS + n);
			it.text = text(b, TEXT_ITEMS_ABOUT + n);
			if (k != CONSUMABLE) stats(it, a);
			r->items[k - CONSUMABLE].push_back(std::move(it));
		}

		// the souls
		for (int k = 0; k < SOUL_KINDS; k++)
			for (int n = 0; n < SOULS_OF[k]; n++)
			{
				Soul s;
				s.kind = (SoulKind)k;
				s.number = (uint8_t)n;
				s.name = text(b, TEXT_SOULS[k] + n);
				s.text = text(b, TEXT_SOULS_ABOUT[k] + n);
				if (k == BULLET) s.mp = b.s16(BULLET_TABLE + 0x10 * (uint32_t)(n + 1) + 6);	// (the tables begin with an empty soul)
				if (k == GUARDIAN) s.mp = b.u8(GUARDIAN_TABLE + 12 * (uint32_t)(n + 1) + 4);
				r->souls.push_back(std::move(s));
			}

		// the enemies, and the soul each leaves
		for (int i = 0; i < ENEMIES; i++)
		{
			const uint32_t a = ENEMY_TABLE + ENEMY_SIZE * (uint32_t)i;
			Enemy e;
			e.name = text(b, TEXT_ENEMIES + i);
			e.create = b.u32(a);
			e.update = b.u32(a + 4);
			for (int k = 0; k < 2; k++) e.drop[k] = b.u16(a + 8 + 2 * (uint32_t)k) - 1;
			if (e.drop[0] >= ITEMS || e.drop[1] >= ITEMS) return no(at("an enemy that leaves no item of the game's", a));
			e.hp = b.u16(a + 12);
			e.exp = b.u16(a + 16);
			e.soulRate = b.u8(a + 18);
			e.attack = b.u8(a + 19);
			e.defense = b.u8(a + 20);
			e.dropRate[0] = b.u8(a + 21);
			e.dropRate[1] = b.u8(a + 22);
			const int kind = b.u8(a + 23), number = b.u8(a + 24);
			e.weak = b.u16(a + 26);
			e.resist = b.u16(a + 28);
			if (number)
			{
				e.soul = soulIndex((SoulKind)std::min(kind, (int)SOUL_KINDS), number - 1);
				if (e.soul < 0) return no(at("an enemy with no soul of the game's", a));
				r->souls[(size_t)e.soul].enemies.push_back(i);
			}
			r->enemies.push_back(std::move(e));
		}

		// what the rooms hold: the items, and where each enemy is (put there, or by a spawner that waits for a boss or
		// a flag)
		for (size_t i = 0; i < r->rooms.size(); i++)
			for (const Entity& e : r->rooms[i].entities)
			{
				const Room& m = r->rooms[i];
				const int enemy = e.kind == ENT_ENEMY ? e.id : e.kind == ENT_OBJECT && (e.id == OBJ_BOSS_SPAWNER || e.id == OBJ_FLAG_SPAWNER) ? e.p0 : -1;
				if (enemy >= 0)
				{
					if (enemy >= ENEMIES) return no("a room with no enemy of the game's");
					auto& in = r->enemies[(size_t)enemy].rooms;
					if (in.empty() || in.back() != (int)i) in.push_back((int)i);
				}
				if (e.kind != ENT_ITEM && e.kind != ENT_HARD_ITEM && e.kind != ENT_ALL_SOULS_ITEM) continue;
				Placed p;
				p.flag = e.p0;
				p.when = e.kind == ENT_HARD_ITEM ? When::HARD : e.kind == ENT_ALL_SOULS_ITEM ? When::ALL_SOULS : When::ALWAYS;
				p.room = (int)i;
				p.x = e.x;
				p.y = e.y;
				p.cellX = (uint8_t)std::clamp(m.mapX + (e.x >> 8), 0, MAP_W - 1);
				p.cellY = (uint8_t)std::clamp(m.mapY + e.y / 256, 0, MAP_H - 1);
				p.isSoul = e.id >= 5;
				p.kind = p.isSoul ? (uint8_t)(e.id - 5) : e.id;
				p.index = (uint8_t)(p.isSoul ? e.p1 - 1 : e.p1);
				if (p.isSoul)
				{
					const int s = soulIndex((SoulKind)std::min<int>(p.kind, SOUL_KINDS), e.p1 - 1);
					if (s < 0) return no("a room with no soul of the game's");
					r->souls[(size_t)s].placed = (int)r->placed.size();
				}
				else if (p.kind == GOLD ? !goldAmount(e.p1) : !r->item(p.kind, e.p1)) return no("a room with no item of the game's");
				if (p.flag >= 192) return no("an item with no flag");
				r->placed.push_back(p);
			}
		if (b.bad) return no(at("a table outside the ROM", b.bad));
		return r;
	}

	Collision Rom::collision(int room) const
	{
		Collision c;
		if (room < 0 || room >= (int)rooms.size() || !rooms[(size_t)room].solid || !data) return c;
		const Room& m = rooms[(size_t)room];
		Bytes b{ *data };
		const uint16_t format = b.u16(m.layer + 2);
		const uint32_t tiles = b.u32(m.layer + 8), blocks = b.u32(m.layer + 12);
		std::vector<uint8_t> unpacked;
		const bool packed = format & 2;
		if (packed && !unpackLz77(b, tiles, unpacked, 1 << 20)) return c;
		c.w = m.w * 32;
		c.h = m.h * 32;
		c.tiles.assign((size_t)c.w * c.h, 0);
		for (int y = 0; y < c.h; y++)
			for (int x = 0; x < c.w; x++)
			{
				// blocks of 4x4 tiles, each one maybe mirrored
				const uint16_t v = b.u16(blocks + 2 * (uint32_t)((x >> 2) + ((y >> 2) << 3) * m.w));
				const int block = v & 0x3FFF;
				const bool flipX = v & 0x4000, flipY = v & 0x8000;
				if (!block) continue;
				const uint32_t i = (uint32_t)(((block - 1) << 4) + (flipX ? 3 - (x & 3) : x & 3) + ((flipY ? 3 - (y & 3) : y & 3) << 2));
				uint8_t t = packed ? (i + 4 < unpacked.size() ? unpacked[i + 4] : 0) : b.u8(tiles + i);
				if ((t & TILE_SLOPE) && t != TILE_BLOCK) t ^= (uint8_t)((flipX ? TILE_FLIP : 0) | (flipY ? TILE_SOLID : 0));
				c.tiles[(size_t)y * c.w + x] = t;
			}
		if (b.bad) return Collision();
		return c;
	}
}
