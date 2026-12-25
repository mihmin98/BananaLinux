// banana-ui (kiwami): the Aria of Sorrow companion's look inside a room, opened from the map: its walls, ledges and water
// from the ROM's own collision map, the player when they are in it, the items not taken yet with what they need, and
// where its exits lead.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr float LEFT = 24, TOP = 72, WIDE = 592;		// where the room is drawn, and to the line
		constexpr float LINE = 18, LOWEST = 388;				// the lines under it, down to the legend
		constexpr size_t LINES = 3;
		constexpr uint32_t WATER = 0x5a96e8;

		// what is at a px of the room: 0 air, 1 water, 2 a ledge, 3 solid
		int what(const Collision& k, int x, int y)
		{
			const uint8_t t = k.at(x >> 3, y >> 3);
			if (t == TILE_BLOCK) return 3;
			if (t & TILE_SLOPE)
			{
				const int up = ((t & TILE_BASE) >> 3) + ((((t & TILE_FLIP) ? 7 - x : x) & 7) >> ((t >> 6) - 1));
				if (t & TILE_SOLID ? (y & 7) <= up : (y & 7) >= up) return 3;
			}
			else if (t & TILE_SOLID) return 3;
			else if ((t & TILE_FLOOR) && !(t & TILE_WATER) && (y & 7) < 3) return 2;
			return t & TILE_WATER ? 1 : 0;
		}
		uint32_t over(uint32_t ground, uint32_t colour, float a)
		{
			uint32_t r = 0;
			for (int s = 0; s < 24; s += 8) r |= (uint32_t)std::lround((float)(ground >> s & 255) * (1 - a) + (float)(colour >> s & 255) * a) << s;
			return r;
		}
	}

	bool Pages::canOpen(int room) const
	{
		if (room < 0 || !playing() || d.state->mode == Mode::BOSS_RUSH) return false;
		if (room == d.state->room) return true;
		// (the realm's rooms are no part of the castle's map)
		if (d.rom->rooms[(size_t)room].area == REALM && d.state->mode != Mode::REALM) return false;
		return d.spoilers == Spoilers::ALL || roomSeen(room);
	}

	// (a room not been in stays shut while spoilers are hidden)
	void Pages::openRoom(int room)
	{
		if (!canOpen(room)) return;
		roomOpen = room;
		if (room != d.state->room || mapNear) mapRoom = room;
	}

	// the room's picture at k of the panel's px for one of its own
	void Pages::roomPicture(int width, int height, float k)
	{
		const auto key = std::make_tuple(roomOpen, k, c.light());
		if (roomTex && key == roomKey) return;
		roomKey = key;
		const Collision walls = d.rom->collision(roomOpen);
		const uint32_t air = c.light() ? 0xfaf7f0 : 0x0d0c11, solid = c.light() ? 0x8fa9d6 : 0x46608f, ledge = c.light() ? 0x7a7262 : 0x9a94a8;
		const uint32_t colours[4] = { air, over(air, WATER, 0.38f), ledge, solid };
		rnds::Bitmap b;
		b.w = std::max(1, (int)std::lround((float)width * k)); b.h = std::max(1, (int)std::lround((float)height * k));
		b.px.resize((size_t)b.w * (size_t)b.h * 4);
		// a px of the picture can stand for many of the room's: the most solid of those looked at, or thin floors would go
		const float per = 1 / k;
		const int looks = std::clamp((int)std::ceil(per / 3), 1, 6);
		for (int y = 0; y < b.h; y++)
			for (int x = 0; x < b.w; x++)
			{
				int most = 0;
				for (int j = 0; j < looks && most < 3; j++)
					for (int i = 0; i < looks && most < 3; i++)
						most = std::max(most, what(walls, (int)(((float)x + ((float)i + 0.5f) / (float)looks) * per), (int)(((float)y + ((float)j + 0.5f) / (float)looks) * per)));
				const uint32_t v = colours[most];
				const uint8_t px[4] = { (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v, 255 };
				memcpy(&b.px[((size_t)y * (size_t)b.w + (size_t)x) * 4], px, 4);
			}
		roomTex = c.backend()->upload(b, false);
	}

	void Pages::insideRoom()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const Room& r = rom.rooms[(size_t)roomOpen];
		const SPal& p = c.pal();
		const bool here = s.room == roomOpen, seen = here || roomSeen(roomOpen);
		std::vector<size_t> left;
		if (s.mode != Mode::JULIUS)
			for (size_t i = 0; i < rom.placed.size(); i++)
				if (rom.placed[i].room == roomOpen && s.there(rom.placed[i]) && !s.taken[(size_t)rom.placed[i].flag]) left.push_back(i);

		std::string sub = here || r.area != REALM ? lang::tr(here ? "You are here" : seen ? "Visited" : "Not visited") : "";	// (the game's map doesn't have the realm)
		if (s.mode != Mode::JULIUS) sub += (sub.empty() ? "" : ", ") + (left.empty() ? lang::tr("nothing left") : std::to_string(left.size()) + " " + lang::tr(left.size() == 1 ? "item left" : "items left"));
		header(roomName(roomOpen), sub, true, 368);
		c.box("slot", 392, 10, 110, 36);
		c.textC("Map", true, 14, 447, 19, p.ink, false, 100);
		c.hit(386, 0, 114, 54, [this] { roomOpen = -1; });
		c.box("bubble", 12, 58, 616, 358);

		// the lines under it: the items', then the exits'
		const size_t lines = std::min(left.size(), LINES);
		float y = LOWEST - LINE * (float)(lines + 1);
		const float tall = y - 6 - TOP;

		// the room, as large as fits (one of a single screen has nothing past what the screen shows)
		const int width = r.w == 1 ? 240 : r.w * 256, height = r.h == 1 ? 208 : r.h * 256;
		const float k = std::min(WIDE / (float)width, tall / (float)height);
		const float x0 = std::round(LEFT + (WIDE - (float)width * k) / 2), y0 = std::round(TOP + (tall - (float)height * k) / 2);
		if (r.solid)
		{
			roomPicture(width, height, c.X(k));
			if (roomTex) c.backend()->draw(roomTex, std::round(c.X(x0)), std::round(c.X(y0)), std::round((float)width * c.X(k)), std::round((float)height * c.X(k)), Color(1, 1, 1, 1));
		}
		else c.textC("Its walls aren't in the game's own tables", false, 14, 320, 170, p.muted, false, 560);
		const auto at = [&](int px, int py) { return std::pair(x0 + (float)std::clamp(px, 0, width) * k, y0 + (float)std::clamp(py, 0, height) * k); };
		if (here)
		{
			// (the player's place is where the feet are)
			const auto [x, feet] = at(s.x, s.y);
			const float w = std::max(5.0f, 14 * k), h = std::max(9.0f, 31 * k);
			const float top = std::max(y0, feet - h);
			c.fill(x - w / 2 - 1, top - 1, w + 2, h + 2, Color::hex(c.light() ? 0xffffff : 0x17161c));
			c.fill(x - w / 2, top, w, h, Color::hex(c.light() ? 0x17161c : 0xf6f3ff));
		}

		std::vector<std::array<float, 4>> labels;		// where the items' names are, for the next to keep off them
		for (size_t i : left)
		{
			const Placed& it = rom.placed[i];
			const bool now = d.reach && d.reach->items[i].reached;
			const auto [x, yy] = at(it.x, it.y);
			c.fill(x - 6, yy - 6, 12, 12, Color::hex(c.light() ? 0xffffff : 0x17161c));
			c.fill(x - 5, yy - 5, 10, 10, now || !d.reach ? c.pal().accent : p.muted);
			const std::string label = itemLabel(it, s, rom, d.spoilers);
			const float w = c.measure(label, true, 12) + 14, lx = std::clamp(x - w / 2, LEFT, LEFT + WIDE - w);
			float ly = yy - 28;
			if (ly < TOP - 6) ly = yy + 10;
			for (bool moved = true; moved;)
			{
				moved = false;
				for (const auto& o : labels)
					if (lx < o[0] + o[2] && o[0] < lx + w && ly < o[1] + o[3] && o[1] < ly + 18) ly = o[1] + o[3] + 2, moved = true;
			}
			labels.push_back({ lx, ly, w, 18 });
			c.chip(label, it.isSoul ? soulColour(it.kind) : itemColour(it.kind, it.index), lx, ly);
		}

		for (size_t n = 0; n < lines; n++, y += LINE)
		{
			const Placed& it = rom.placed[left[n]];
			const std::string label = lang::tr(itemLabel(it, s, rom, d.spoilers));
			const float w = c.text(label, true, 13, LEFT + 2, y, p.ink, true, 220);
			c.text(needs(left[n]) + (n + 1 == LINES && left.size() > LINES ? " (+" + std::to_string(left.size() - LINES) + ")" : ""), false, 13, LEFT + 12 + w, y, p.muted, true, 570 - w);
		}
		// where the exits lead, each area and side once
		std::vector<std::string> ways;
		for (const Exit& e : r.exits)
		{
			if (e.room < 0) continue;
			const char* side = e.cellX < 0 ? "left" : e.cellX >= r.w ? "right" : e.cellY < 0 ? "up" : e.cellY >= r.h ? "down" : "inside";
			const std::string way = std::string(lang::tr(areaName(rom.rooms[(size_t)e.room].area))) + " (" + lang::tr(side) + (roomSeen(e.room) || e.room == s.room || s.mode == Mode::REALM ? "" : std::string(", ") + lang::tr("not visited")) + ")";
			if (std::find(ways.begin(), ways.end(), way) == ways.end()) ways.push_back(way);
		}
		std::string exits;
		for (const std::string& w : ways) exits += (exits.empty() ? "" : ", ") + w;
		if (!exits.empty()) c.text(lang::tr("Exits:") + std::string(" ") + exits, false, 12, LEFT + 2, y + 1, p.muted, true, 588);

		c.fill(26, 397, 7, 7, Color::hex(c.light() ? 0x17161c : 0xf6f3ff));
		float x = 37 + c.text("You", false, 12, 37, 393, p.muted) + 12;
		const auto one = [&](const Color& colour, const char* t) { c.fill(x, 397, 7, 7, colour); x += 11 + c.text(t, false, 12, x + 11, 393, p.muted) + 12; };
		one(Color::hex(WATER), "Water");
		if (s.mode == Mode::JULIUS || !d.reach) return;
		one(p.accent, "Can get now");
		one(p.muted, "Not yet");
	}

	// what an item takes: "You can get it now with Undine equipped"
	std::string Pages::needs(size_t placed) const
	{
		if (!d.reach) return "";
		const Reach::Got& g = d.reach->items[placed];
		if (!g.reached) return lang::tr("Not within reach yet");
		std::string t = lang::tr("You can get it now"), with;
		for (int soul : equipSouls(g.equip, *d.state)) with += (with.empty() ? "" : " + ") + d.rom->souls[(size_t)soul].name;
		if (!with.empty()) t += ": " + std::string(lang::tr("equip")) + " " + with;
		if (g.wall >= 0 && wallShown(g.wall, *d.state, d.spoilers)) t += ", " + std::string(lang::tr("behind a wall that breaks"));
		return t;
	}
}
