#pragma once
// A made-up ROM with the layout of Castlevania: Aria of Sorrow's tables and invented names ("Weapon 7", "Bullet 12"),
// so that the companion's tests need no ROM: MadeUp's constructor writes every table (enemies, items, souls and their
// texts), map() the rooms it is given. Its SHA-1 is nobody's, so banana-ui takes it only with KIWAMI_ARIA_SHA1.
#include "kiwami/aria/rom.h"
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace madeup
{
	namespace aria = banana::kiwami::aria;

	struct Exit { int to, cellX, cellY; };	// (to: the room's place in the list given to map)
	struct Room
	{
		int area = 0, x = 0, y = 0, w = 1, h = 1;
		bool packed = false;				// its collision map LZ77, as about a third of the game's are
		std::vector<Exit> exits;
		std::vector<aria::Entity> entities;
		std::function<uint8_t(int, int)> tile;	// a tile of its collision map; none: a floor and a wall around it
		bool save = false, warp = false;
	};

	struct MadeUp
	{
		std::vector<uint8_t> rom;
		uint32_t free = 0x08530000;			// (past the last of the game's tables)
		std::vector<uint32_t> roomAt, layerAt;	// each room's record, and its collision layer's

		void w8(uint32_t a, uint32_t v) { rom[a - 0x08000000] = (uint8_t)v; }
		void w16(uint32_t a, uint32_t v) { w8(a, v); w8(a + 1, v >> 8); }
		void w32(uint32_t a, uint32_t v) { w16(a, v); w16(a + 2, v >> 16); }
		uint32_t take(size_t n) { const uint32_t a = free; free += (uint32_t)((n + 3) & ~(size_t)3); if (free - 0x08000000 > rom.size()) rom.resize(free - 0x08000000); return a; }
		void text(int id, const std::string& s)
		{
			const uint32_t a = take(s.size() + 4);
			w8(a, 1);
			for (size_t i = 0; i < s.size(); i++) w8(a + 2 + (uint32_t)i, (uint8_t)s[i]);
			w8(a + 2 + (uint32_t)s.size(), 6);		// (the game's end in a line break, then the end)
			w8(a + 3 + (uint32_t)s.size(), 10);
			w32(0x08506B38 + 4 * (uint32_t)id, a);
		}

		// the soul an enemy leaves: the 110 that don't lie in the castle, in order, then none for the last three
		static bool lies(int kind, int n) { return kind == aria::GUARDIAN ? n < 3 : kind == aria::ENCHANTED ? n < 2 : kind == aria::ABILITY && n != 3; }

		MadeUp() : rom(0x540000, 0)
		{
			memcpy(&rom[0xA0], "CASTLEVANIA2A2CE", 16);
			static const char* const IK[] = { "Item", "Weapon", "Armor" };
			for (int n = 0; n < 136; n++)
			{
				const int k = n < 32 ? 0 : n < 91 ? 1 : 2, i = n - (k == 0 ? 0 : k == 1 ? 32 : 91);
				const uint32_t a = (k == 0 ? 0x08505B3C : k == 1 ? 0x08505D3C : 0x085063B0) + (uint32_t)(i * (k == 0 ? 0x10 : k == 1 ? 0x1C : 0x14));
				w16(a, (uint32_t)n);
				if (k) { w8(a + 10, k == 1 ? 10 + i : 0); w8(a + 11, k == 2 ? 1 + i : 0); w8(a + 12, (uint8_t)(i % 5 - 2)); }
				// (the longest name the game has is 17 letters)
				text(0x5B + n, n == 90 ? "Weapon Seventeen!" : std::string(IK[k]) + " " + std::to_string(i));
				text(0x15C + n, "About " + std::string(IK[k]) + " " + std::to_string(i) + ".\x06Its second line.");
			}
			static const char* const SK[] = { "Bullet", "Guardian", "Enchanted", "Ability" };
			static const int NAMES[] = { 0xE3, 0x11B, 0x133, 0x156 }, ABOUT[] = { 0x1E4, 0x21C, 0x234, 0x257 };
			std::vector<std::pair<int, int>> dropped;
			for (int k = 0; k < 4; k++)
				for (int n = 0; n < aria::SOULS_OF[k]; n++)
				{
					text(NAMES[k] + n, std::string(SK[k]) + " " + std::to_string(n));
					text(ABOUT[k] + n, "What " + std::string(SK[k]) + " " + std::to_string(n) + " does, by pressing \x10 + \x0C.");
					if (k == 0) w16(0x080E1598 + 16 * (uint32_t)(n + 1) + 6, (uint32_t)(5 + n));
					if (k == 1) w8(0x080E192C + 12 * (uint32_t)(n + 1) + 4, (uint32_t)(2 + n));
					if (!lies(k, n)) dropped.push_back({ k, n });
				}
			for (int i = 0; i < 113; i++)
			{
				const uint32_t a = 0x080E9644 + 0x24 * (uint32_t)i;
				w32(a, 0x08001001 + 16 * (uint32_t)i);
				w32(a + 4, 0x08002001 + 16 * (uint32_t)i);
				w16(a + 8, i % 3 ? 0 : 1 + (uint32_t)i);
				w16(a + 10, i % 4 ? 0 : 33 + (uint32_t)(i / 4));
				w16(a + 12, 100 + (uint32_t)i);
				w16(a + 16, 10 + (uint32_t)i);
				w8(a + 18, (uint32_t)(8 + i % 24));
				w8(a + 19, 20); w8(a + 20, 5); w8(a + 21, 25); w8(a + 22, 30);
				if (i < (int)dropped.size()) { w8(a + 23, (uint32_t)dropped[(size_t)i].first); w8(a + 24, (uint32_t)dropped[(size_t)i].second + 1); }
				w16(a + 26, 1u << (i % 9)); w16(a + 28, 1u << (i * 5 % 9));
				text(0x25D + i, i == 112 ? "Longest Enemy Name" : "Enemy " + std::to_string(i));
			}
			for (uint32_t i = 0; i < 64 * 47; i++) w16(0x08116650 + 2 * i, 0xFFFF);
			for (uint32_t i = 0; i < 13; i++) { w8(0x081183B0 + 2 * i, i); w8(0x081183B1 + 2 * i, (uint32_t)-(int)(20 + i)); }
			w32(0x08001990, 0x0850E968);
		}

		// LZ77 as the GBA's BIOS reads it: a run of one byte is a reference one back, the rest is as it is
		std::vector<uint8_t> pack(const std::vector<uint8_t>& d)
		{
			std::vector<uint8_t> o = { 0x10, (uint8_t)d.size(), (uint8_t)(d.size() >> 8), (uint8_t)(d.size() >> 16) };
			for (size_t i = 0; i < d.size();)
			{
				const size_t flags = o.size();
				o.push_back(0);
				for (int bit = 0; bit < 8 && i < d.size(); bit++)
				{
					size_t run = 0;
					while (i && run < 18 && i + run < d.size() && d[i + run] == d[i - 1]) run++;
					if (run < 3) { o.push_back(d[i++]); continue; }
					o[flags] |= (uint8_t)(0x80 >> bit);
					o.push_back((uint8_t)((run - 3) << 4));
					o.push_back(0);
					i += run;
				}
			}
			return o;
		}

		// the rooms, in the order of their areas; the map's cells are their screens, with walls around each room and a
		// door on both sides where one has an exit
		void map(const std::vector<Room>& rooms)
		{
			uint32_t lists = take(rooms.size() * 4);
			for (int a = 0, n = 0; a < 12; a++)
			{
				// (the lists end where the lists' own list begins, as in the game: here it follows them)
				w32(0x0850E968 + 4 * (uint32_t)a, lists + 4 * (uint32_t)n);
				while (n < (int)rooms.size() && rooms[(size_t)n].area == a) n++;
			}
			const uint32_t own = take(48);
			for (uint32_t a = 0; a < 12; a++) w32(own + 4 * a, (uint32_t)(rom[0x50E968 + 4 * a] | rom[0x50E969 + 4 * a] << 8 | rom[0x50E96A + 4 * a] << 16 | rom[0x50E96B + 4 * a] << 24));
			w32(0x08001990, own);
			roomAt.clear(); layerAt.clear();
			for (size_t i = 0; i < rooms.size(); i++) { roomAt.push_back(take(36)); w32(lists + 4 * (uint32_t)i, roomAt[i]); }
			int area = -1, number = 0;
			for (size_t i = 0; i < rooms.size(); i++)
			{
				const Room& r = rooms[i];
				number = r.area == area ? number + 1 : 0;
				area = r.area;
				const uint32_t p = roomAt[i], layers = take(48), layer = take(16);
				layerAt.push_back(layer);
				// its collision map: every block of 4x4 tiles its own
				const int bw = r.w * 8, bh = r.h * 8;
				std::vector<uint8_t> tiles(r.packed ? 4 : 0);
				const uint32_t blocks = take((size_t)(bw * bh * 2));
				for (int by = 0; by < bh; by++)
					for (int bx = 0; bx < bw; bx++)
					{
						w16(blocks + 2 * (uint32_t)(by * bw + bx), (uint32_t)(by * bw + bx + 1));
						for (int t = 0; t < 16; t++)
						{
							const int x = bx * 4 + (t & 3), y = by * 4 + (t >> 2);
							const bool wall = x == 0 || x == r.w * 32 - 1 || y < 6 || y >= r.h * 32 - 7;
							tiles.push_back(r.tile ? r.tile(x, y) : wall ? 0xFF : 0);
						}
					}
				if (r.packed) tiles = pack(tiles);
				const uint32_t td = take(tiles.size());
				for (size_t k = 0; k < tiles.size(); k++) w8(td + (uint32_t)k, tiles[k]);
				w8(layer, (uint32_t)r.w); w8(layer + 1, (uint32_t)r.h); w16(layer + 2, r.packed ? 2 : 0);
				w32(layer + 8, td); w32(layer + 12, blocks);
				w32(layers + 12 + 8, layer);		// (the second layer, as in the game)
				w32(p + 8, layers);
				const uint32_t ents = take(12 * (r.entities.size() + 1)), exits = take(16 * r.exits.size());
				for (size_t k = 0; k <= r.entities.size(); k++)
				{
					const uint32_t e = ents + 12 * (uint32_t)k;
					if (k == r.entities.size()) { w16(e, 0x7FFF); w16(e + 2, 0x7FFF); break; }
					const aria::Entity& n = r.entities[k];
					w16(e, (uint16_t)n.x); w16(e + 2, (uint16_t)n.y); w8(e + 4, (uint32_t)k); w8(e + 5, n.kind); w8(e + 6, n.id); w8(e + 7, n.flags);
					w16(e + 8, n.p0); w16(e + 10, n.p1);
				}
				for (size_t k = 0; k < r.exits.size(); k++)
				{
					const uint32_t e = exits + 16 * (uint32_t)k;
					w32(e, roomAt[(size_t)r.exits[k].to]); w8(e + 4, (uint8_t)r.exits[k].cellX); w8(e + 5, (uint8_t)r.exits[k].cellY);
				}
				w32(p + 20, ents); w32(p + 24, exits); w16(p + 28, (uint32_t)r.exits.size());
				w16(p + 34, (uint32_t)(r.x | r.y << 7));
				for (int y = 0; y < r.h; y++)
					for (int x = 0; x < r.w; x++)
					{
						const int c = (r.y + y) * 64 + r.x + x;
						w16(0x08116650 + 2 * (uint32_t)c, (uint32_t)(r.area << 6 | number) | (r.save ? 0x8000u : 0) | (r.warp ? 0x4000u : 0));
						if (!x) edge(r.x, r.y + y, true, aria::Edge::WALL);
						if (!y) edge(r.x + x, r.y, false, aria::Edge::WALL);
						if (x == r.w - 1) edge(r.x + x + 1, r.y + y, true, aria::Edge::WALL);
						if (y == r.h - 1) edge(r.x + x, r.y + y + 1, false, aria::Edge::WALL);
					}
			}
			for (const Room& r : rooms)
				for (const Exit& e : r.exits)
				{
					const bool side = e.cellX < 0 || e.cellX >= r.w;
					edge(r.x + (e.cellX < 0 ? 0 : e.cellX), r.y + (side ? e.cellY : e.cellY < 0 ? 0 : e.cellY), side, aria::Edge::DOOR);
				}
		}
		void edge(int x, int y, bool left, aria::Edge e)
		{
			if (x < 0 || y < 0 || x >= 64 || y >= 47) return;
			const int i = y * 64 + x, shift = (i & 1 ? 0 : 4) + (left ? 0 : 2);
			uint8_t& b = rom[0x117DD0 + (size_t)i / 2];
			b = (uint8_t)((b & ~(3 << shift)) | (int)e << shift);
		}
	};

	// four rooms: a start of two screens with an item, a tall one over it with a soul and an enemy, a packed one with a
	// hard mode item and a slope, and one of another area with an item for every soul owned
	inline std::vector<Room> four()
	{
		std::vector<Room> r(4);
		r[0] = { 0, 2, 20, 2, 1, false, { { 1, 0, -1 }, { 2, 2, 0 } }, { { 300, 180, aria::ENT_ITEM, 3, 0, 20, 5 }, { 60, 180, aria::ENT_ENEMY, 7, 0, 0, 0 } }, {}, true, false };
		r[1] = { 0, 2, 18, 1, 2, false, { { 0, 0, 2 } }, { { 100, 400, aria::ENT_ITEM, 5 + aria::ABILITY, 0, 1, 1 }, { 60, 100, aria::ENT_OBJECT, aria::OBJ_BOSS_SPAWNER, 0, 21, 8 } }, {}, false, false };
		r[2] = { 0, 4, 20, 1, 1, true, { { 0, -1, 0 }, { 3, 1, 0 } }, { { 120, 100, aria::ENT_HARD_ITEM, 4, 0, 40, 30 }, { 90, 180, aria::ENT_ITEM, 1, 0, 41, 4 } },
			[](int x, int y) { return (uint8_t)(y >= 25 ? 0xFF : y == 24 && x >= 8 && x < 16 ? 0x42 | (x & 1) << 4 : y == 12 && x > 20 ? aria::TILE_FLOOR : y >= 20 && x > 24 ? aria::TILE_WATER : 0); }, false, true };
		r[3] = { 1, 5, 20, 1, 1, false, { { 2, -1, 0 } }, { { 50, 180, aria::ENT_ALL_SOULS_ITEM, 4, 0, 42, 44 } }, {}, false, false };
		return r;
	}
}
