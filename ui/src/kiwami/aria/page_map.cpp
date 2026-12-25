// banana-ui (kiwami): the Aria of Sorrow companion's Map: the castle as far as the player has been, whole or twice as
// large and dragged with a finger, the room picked on it, and the areas with something to get now. In the Chaotic Realm,
// which isn't on the game's own map, the current room alone.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr float CELL = 8;							// a cell of the whole castle; near, twice that
		constexpr int COLUMNS = 50, ROWS = 35;				// what the castle takes of the map (the realm's rows are below)
		constexpr uint32_t SAVE = 0xc8504a, WARP = 0xd8a838;
		struct Colours { uint32_t seen, lit, unseen, you; };
		Colours colours(bool light) { return light ? Colours{ 0x8fa9d6, 0x5f80bb, 0xd3cabb, 0x17161c } : Colours{ 0x46608f, 0x6d8cc4, 0x34323e, 0xf6f3ff }; }
		uint32_t rgb(const Color& c)
		{
			const auto b = [](float v) { return (uint32_t)std::lround(std::clamp(v, 0.0f, 1.0f) * 255); };
			return b(c.r) << 16 | b(c.g) << 8 | b(c.b);
		}
		uint32_t mix(uint32_t a, uint32_t b)
		{
			return ((a >> 1) & 0x7f7f7f) + ((b >> 1) & 0x7f7f7f);
		}
	}

	bool Pages::roomSeen(int room) const
	{
		const Room& r = d.rom->rooms[(size_t)room];
		for (int y = r.mapY; y < r.mapY + r.h; y++)
			for (int x = r.mapX; x < r.mapX + r.w; x++)
				if (d.state->seen(x, y) && d.rom->cell(x, y).room == room) return true;
		return false;
	}

	bool Pages::cellShown(int x, int y) const
	{
		if (x < 0 || y < 0 || x >= COLUMNS || y >= ROWS) return false;
		return d.rom->cell(x, y).room >= 0 && (d.state->seen(x, y) || d.spoilers == Spoilers::ALL);
	}

	// the castle's picture, made again only when something in it is different
	void Pages::mapPicture()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const bool all = d.spoilers == Spoilers::ALL;
		const bool marks = all && s.mode == Mode::CASTLE;
		std::vector<uint64_t> key(s.visited.begin(), s.visited.end());
		key.push_back((uint64_t)mapNear | (uint64_t)all << 1 | (uint64_t)c.light() << 2 | (uint64_t)(uint8_t)mapArea << 8 | (uint64_t)(uint32_t)s.room << 16);
		uint64_t walls = 0;
		for (int i = 0; i < WALLS; i++) walls |= (uint64_t)s.flags[(size_t)i] << i;
		key.push_back(walls);
		// the items' marks: 0 none, 1 not yet, 2 to get now
		std::vector<uint8_t> mark(marks ? (size_t)(MAP_W * MAP_H) : 0);
		if (marks)
			for (size_t i = 0; i < rom.placed.size(); i++)
			{
				const Placed& p = rom.placed[i];
				if (s.taken[(size_t)p.flag] || !s.there(p)) continue;
				const bool now = d.reach && d.reach->items[i].reached;
				uint8_t& m = mark[(size_t)(p.cellY * MAP_W + p.cellX)];
				m = std::max<uint8_t>(m, now ? 2 : 1);
				key.push_back((uint64_t)i << 1 | now);
			}
		if (mapTex && key == mapKey) return;
		mapKey = std::move(key);

		const float cell = c.X(mapNear ? CELL * 2 : CELL);
		const auto at = [&](int i) { return (int)std::lround((float)i * cell); };
		rnds::Bitmap b;
		b.w = at(COLUMNS); b.h = at(ROWS);
		b.px.assign((size_t)b.w * (size_t)b.h * 4, 0);
		const auto fill = [&](int x0, int y0, int x1, int y1, uint32_t colour, uint8_t alpha = 255)
		{
			const uint8_t px[4] = { (uint8_t)(colour >> 16), (uint8_t)(colour >> 8), (uint8_t)colour, alpha };
			for (int y = std::max(y0, 0); y < std::min(y1, b.h); y++)
				for (int x = std::max(x0, 0); x < std::min(x1, b.w); x++) memcpy(&b.px[((size_t)y * (size_t)b.w + (size_t)x) * 4], px, 4);
		};
		const Colours k = colours(c.light());
		const int line = std::max(1, (int)std::lround(c.X(mapNear ? 2 : 1)));
		const auto broken = [&](int x, int y, bool left)
		{
			for (int i = 0; i < WALLS; i++)
				if (const WallEdge& w = rom.walls[(size_t)i]; w.x == x && w.y == y && w.left == left) return (bool)s.flags[(size_t)i];
			return false;
		};
		for (int y = 0; y < ROWS; y++)
			for (int x = 0; x < COLUMNS; x++)
			{
				if (!cellShown(x, y)) continue;
				const Cell& e = rom.cell(x, y);
				const Room& r = rom.rooms[(size_t)e.room];
				uint32_t colour = r.area == mapArea || e.room == s.room ? k.lit : k.seen;
				if (e.save || e.warp) colour = e.save ? SAVE : WARP;
				if (!s.seen(x, y)) colour = e.save || e.warp || r.area == mapArea ? mix(colour, k.unseen) : k.unseen;
				const int x0 = at(x), y0 = at(y), x1 = at(x + 1), y1 = at(y + 1);
				fill(x0, y0, x1, y1, colour);
				// the walls between the cells: a gap, with the way through left in a door's; a wall still to break only
				// where everything is shown
				const auto edge = [&](Edge kind, bool left)
				{
					if (kind == Edge::OPEN) return;
					const bool wall = kind == Edge::BREAKABLE && !broken(x, y, left);
					const bool through = kind == Edge::DOOR || (kind == Edge::BREAKABLE && !wall);
					const uint32_t shown = wall && all ? rgb(c.warn()) : 0;
					const int len = left ? y1 - y0 : x1 - x0, a = through ? len * 3 / 8 : len, z = through ? len - len * 3 / 8 : len;
					for (const auto& [from, to] : { std::pair(0, a), std::pair(z, len) })
						if (left) fill(x0, y0 + from, x0 + line, y0 + to, shown, shown ? 255 : 0);
						else fill(x0 + from, y0, x0 + to, y0 + line, shown, shown ? 255 : 0);
				};
				edge(e.left, true);
				edge(e.top, false);
				if (marks && mark[(size_t)(y * MAP_W + x)])
				{
					const int size = std::max(3, (int)std::lround(cell * 0.4f)), mx = (x0 + line + x1 - size) / 2, my = (y0 + line + y1 - size) / 2;
					fill(mx, my, mx + size, my + size, mark[(size_t)(y * MAP_W + x)] == 2 ? rgb(c.pal().accent) : rgb(c.pal().muted));
				}
			}
		mapTex = c.backend()->upload(b, false);
	}

	// the room nearest to a point of the castle, in cells, no further than a cell and a half
	int Pages::roomNear(float x, float y) const
	{
		float best = 1.5f * 1.5f;
		int room = -1;
		for (int cy = 0; cy < ROWS; cy++)
			for (int cx = 0; cx < COLUMNS; cx++)
			{
				if (!cellShown(cx, cy)) continue;
				const float dx = std::max({ (float)cx - x, 0.0f, x - (float)(cx + 1) }), dy = std::max({ (float)cy - y, 0.0f, y - (float)(cy + 1) });
				if (dx * dx + dy * dy < best) best = dx * dx + dy * dy, room = d.rom->cell(cx, cy).room;
			}
		return room;
	}

	// the castle within a box of the page, from the cell px (fromX, fromY) on
	void Pages::castle(float x, float y, float w, float h, float fromX, float fromY)
	{
		const float cell = mapNear ? CELL * 2 : CELL;
		mapPicture();
		rnds::Backend* be = c.backend();
		const float x0 = std::round(c.X(x)), y0 = std::round(c.X(y));
		const float ox = x0 - std::round(c.X(fromX)), oy = y0 - std::round(c.X(fromY));
		be->pushClip(x0, y0, std::round(c.X(x + w)) - x0, std::round(c.X(y + h)) - y0);
		if (mapTex) be->draw(mapTex, ox, oy, std::round(c.X(cell * COLUMNS)), std::round(c.X(cell * ROWS)), Color(1, 1, 1, 1));
		const auto box = [&](float bx, float by, float bw, float bh, const Color& colour)	// in cells
		{
			const float k = c.X(cell), px = std::round(bx * k), py = std::round(by * k);
			be->fill(ox + px, oy + py, std::round((bx + bw) * k) - px, std::round((by + bh) * k) - py, colour);
		};
		const State& s = *d.state;
		if (mapRoom >= 0)
		{
			const Room& r = d.rom->rooms[(size_t)mapRoom];
			const float t = mapNear ? 0.125f : 0.2f, rx = r.mapX, ry = r.mapY, rw = r.w, rh = r.h;
			box(rx, ry, rw, t, c.pal().ink); box(rx, ry + rh - t, rw, t, c.pal().ink);
			box(rx, ry, t, rh, c.pal().ink); box(rx + rw - t, ry, t, rh, c.pal().ink);
		}
		box((float)s.cellX + 0.25f, (float)s.cellY + 0.2f, 0.5f, 0.6f, Color::hex(colours(c.light()).you));
		be->popClip();
	}

	void Pages::mapLegend(float x)
	{
		const float y = 393;
		const auto one = [&](uint32_t colour, const char* what)
		{
			c.fill(x, y + 4, 7, 7, Color::hex(colour));
			x += 11 + c.text(what, false, 12, x + 11, y, c.pal().muted) + 12;
		};
		one(colours(c.light()).you, "You");
		if (d.state->mode == Mode::REALM) return;
		one(SAVE, "Save");
		one(WARP, "Warp");
		if (d.spoilers == Spoilers::HIDDEN || d.state->mode != Mode::CASTLE) return;
		one(rgb(c.pal().accent), "Can get now");
		one(rgb(c.pal().muted), "Not yet");
	}

	void Pages::map()
	{
		if (roomOpen >= 0) { insideRoom(); return; }
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		const bool realm = s.mode == Mode::REALM, castleOn = s.mode == Mode::CASTLE;
		int items = 0, taken = 0;
		for (const Placed& i : rom.placed)
			if (s.there(i)) items++, taken += s.taken[(size_t)i.flag];
		const int part = s.completion();
		std::string sub = std::string(lang::tr("Castle")) + " " + std::to_string(part / 10) + "." + std::to_string(part % 10) + "%";
		if (s.mode != Mode::JULIUS)
			sub += std::string(", ") + lang::tr("items") + " " + std::to_string(taken) + " " + lang::tr("of") + " " + std::to_string(items) +
				", " + lang::tr("souls") + " " + std::to_string(s.soulsOwned()) + " " + lang::tr("of") + " " + std::to_string(SOULS);
		header(s.room < 0 ? "Map" : areaName(rom.rooms[(size_t)s.room].area), sub, false, realm ? 482 : 368);

		if (realm)
		{
			// the current room alone, its cells as large as fit
			c.box("bubble", 12, 58, 418, 358);
			if (s.room >= 0)
			{
				const Room& r = rom.rooms[(size_t)s.room];
				const float cell = std::floor(std::min({ 48.0f, 390.0f / r.w, 310.0f / r.h }));
				const float x = std::round(221 - cell * r.w / 2), y = std::round(228 - cell * r.h / 2);
				const Colours k = colours(c.light());
				for (int cy = 0; cy < r.h; cy++)
					for (int cx = 0; cx < r.w; cx++)
						if (rom.cell(r.mapX + cx, r.mapY + cy).room == s.room)
							c.fill(x + (float)cx * cell, y + (float)cy * cell, cell - 1, cell - 1, Color::hex(rom.cell(r.mapX + cx, r.mapY + cy).save ? SAVE : k.lit));
				c.fill(x + ((float)(s.cellX - r.mapX) + 0.3f) * cell, y + ((float)(s.cellY - r.mapY) + 0.25f) * cell, cell * 0.4f, cell * 0.5f, Color::hex(k.you));
			}
			mapLegend(24);
		}
		else
		{
			c.box("slot", 392, 10, 110, 36);
			c.textC(mapNear ? "Zoom out" : "Zoom in", true, 14, 447, 19, p.ink, false, 100);
			c.hit(386, 0, 114, 54, [this] { mapNear = !mapNear; mapFollow = true; mapCentred = false; });
			if (mapNear) { mapNearView(); return; }
			c.box("bubble", 12, 58, 418, 358);
			const float x = 21, y = 87;
			castle(x, y, CELL * COLUMNS, CELL * ROWS, 0, 0);
			c.hit(12, 58, 418, 332, [this, x, y] { mapRoom = roomNear((c.tapX() - x) / CELL, (c.tapY() - y) / CELL); }, false);
			mapLegend(24);
		}

		// the room picked, or the one the player is in
		const int room = mapRoom >= 0 && !realm ? mapRoom : s.room;
		c.box("hero", 438, 58, 190, 132);
		if (room >= 0)
		{
			const Room& r = rom.rooms[(size_t)room];
			const bool seen = realm || room == s.room || roomSeen(room);
			c.text(room == s.room ? "You are here" : "Room picked", false, 12, 450, 68, p.muted, false, 166);
			c.text(areaName(r.area), true, c.fitting(areaName(r.area), true, 16, 166), 450, 83, p.ink, false, 166);
			c.text(std::string(lang::tr("Room")) + " " + std::to_string(r.number) + ", " + lang::tr(seen ? "visited" : "not visited"), false, 12, 450, 104, p.muted, true, 166);
			if (s.mode != Mode::JULIUS && (seen || d.spoilers == Spoilers::ALL))
			{
				std::string first;
				int left = 0;
				for (const Placed& i : rom.placed)
					if (i.room == room && s.there(i) && !s.taken[(size_t)i.flag] && !left++) first = itemLabel(i, s, rom, d.spoilers);
				if (!left) c.text("Nothing left here", false, 12, 450, 121, p.muted, false, 166);
				else c.text(first + (left > 1 ? " +" + std::to_string(left - 1) : ""), true, 12, 450, 121, c.accent(), true, 166);
			}
			if (canOpen(room)) c.button("Look inside", true, 450, 146, 166, 32, [this, room] { openRoom(room); });
			else c.wrap("Opens once you have been there", 12, 450, 146, 166, 2, p.muted);
		}

		// the areas with something to get, the most first
		if (!castleOn && !realm) return;
		c.text("To get now", true, 15, 444, 198, p.ink, false, 180);
		struct Row { int area, count; };
		std::vector<Row> rows;
		if (d.now)
			for (int a = 0; a < AREAS; a++)
				if (const int n = d.now->itemsIn[(size_t)a] + d.now->soulsIn[(size_t)a]) rows.push_back({ a, n });
		std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.count > b.count; });
		if (rows.empty()) { c.wrap(d.now ? "Nothing new for now: go on with the story." : "Not known for this game.", 13, 444, 222, 180, 4, p.muted); return; }
		const int id = list(Page::MAP, 0);
		float y = c.beginList(id, 436, 218, 196, 198);
		for (const Row& r : rows)
		{
			const bool on = r.area == mapArea;
			c.box(on ? "pick" : "slot", 438, y + 1, 184, 30);
			const float w = c.textR(std::to_string(r.count), true, 13, 612, y + 8, on ? p.onPick : c.accent(), true);
			const float size = c.fitting(areaName(r.area), true, 13, 158 - w);
			c.text(areaName(r.area), true, size, 448, y + 16 - size * 0.62f, on ? p.onPick : p.ink, false, 158 - w);
			c.hit(438, y, 184, 33, [this, a = r.area] { areaTapped(a); });
			y += 33;
		}
		c.endList(id, y);
	}

	// the first tap lights the area on the map, the second puts it out
	void Pages::areaTapped(int area) { mapArea = mapArea == area ? -1 : area; }

	void Pages::mapNearView()
	{
		constexpr float X = 20, Y = 66, W = 600, H = 322, K = CELL * 2;
		const State& s = *d.state;
		// on the room picked or the player; it goes with the player until it is dragged
		if (mapFollow && (!mapCentred || mapRoom < 0))
		{
			float x = (float)s.cellX + 0.5f, y = (float)s.cellY + 0.5f;
			if (mapRoom >= 0) { const Room& r = d.rom->rooms[(size_t)mapRoom]; x = (float)r.mapX + (float)r.w / 2; y = (float)r.mapY + (float)r.h / 2; }
			mapX = x * K - W / 2; mapY = y * K - H / 2;
			mapCentred = true;
		}
		const auto keep = [this] { mapX = std::clamp(mapX, 0.0f, K * COLUMNS - W); mapY = std::clamp(mapY, 0.0f, K * ROWS - H); };
		keep();
		c.box("bubble", 12, 58, 616, 358);
		castle(X, Y, W, H, mapX, mapY);
		c.hit(X, Y, W, H, [this] { openRoom(roomNear((c.tapX() - X + mapX) / K, (c.tapY() - Y + mapY) / K)); mapCentred = true; }, false);
		c.drag(X, Y, W, H, [this, keep](float dx, float dy) { mapX -= dx; mapY -= dy; mapFollow = false; keep(); });
		mapLegend(26);
		if (mapRoom >= 0)
		{
			const Room& r = d.rom->rooms[(size_t)mapRoom];
			c.textR(std::string(lang::tr(areaName(r.area))) + ", " + lang::tr("room") + " " + std::to_string(r.number), false, 12, 614, 393, c.pal().ink, true, 260);
		}
		else c.textR("Tap a room to look inside", false, 12, 614, 393, c.pal().muted, false, 260);
	}
}
