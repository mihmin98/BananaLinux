// banana-ui (kiwami): the Aria of Sorrow companion's Progress: how far the save is in the castle, its items, souls,
// enemies, warp rooms and bosses, and what the ending depends on.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr int CHAOS = 0x70;					// the last boss, among the enemies
		constexpr int BOOKS_AT = 26, BOOKS = 3;		// the ancient books, among the consumables
		struct EndingSoul { SoulKind kind; int number; };
		constexpr EndingSoul ENDING[] = { { BULLET, 43 }, { GUARDIAN, 1 }, { ENCHANTED, 6 } };	// Flame Demon, Giant Bat, Succubus
	}

	// the castle's bosses in a box: beaten, within reach, or neither; a tap opens one
	void Pages::bossList(float x, float y, float w, float h)
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		c.box("bubble", x, y, w, h);
		std::vector<Boss> all;
		for (const Boss& b : bosses())
			if (s.mode != Mode::JULIUS || b.enemy != CHAOS) all.push_back(b);		// (Julius' game ends with Graham)
		int done = 0;
		for (const Boss& b : all) done += s.bosses >> b.bit & 1;
		c.text("Bosses", true, 15, x + 14, y + 11, p.ink, false, 160);
		c.textR(std::to_string(done) + " " + lang::tr("of") + " " + std::to_string(all.size()), true, 15, x + w - 14, y + 11, c.accent(), true);
		const float row = std::min(29.0f, (h - 46) / (float)all.size());
		float at = y + 38;
		for (const Boss& b : all)
		{
			const bool done = s.bosses >> b.bit & 1, near = !done && d.reach && (d.reach->bosses >> b.bit & 1);
			const std::string name = bossLabel(b, s, rom, d.spoilers);
			const std::vector<int>& in = rom.enemies[b.enemy].rooms;
			const std::string area = in.empty() ? "" : lang::tr(areaName(rom.rooms[(size_t)in[0]].area));
			c.fill(x + 16, at + 4, 11, 11, done ? c.good() : near ? c.accent() : c.track());
			const float r = c.textR(done ? "beaten" : near ? "within reach" : "", false, 12, x + w - 14, at + 2, near ? c.accent() : p.muted);
			// (one not met is told by its area)
			c.text(name == UNKNOWN && !area.empty() ? name + ", " + area : name, true, 14, x + 36, at, done ? p.ink : p.muted, true, w - 58 - r);
			c.hit(x + 6, at - 4, w - 12, row, [this, e = (int)b.enemy] { openEnemy(e); });
			at += row;
		}
	}

	void Pages::progress()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		header("Progress", lang::tr(s.hard ? "Hard game" : "Normal game"));

		int items = 0, taken = 0, books = 0;
		for (const Placed& i : rom.placed)
		{
			const bool had = s.taken[(size_t)i.flag];
			if (s.there(i)) items++, taken += had;
			books += had && !i.isSoul && i.kind == CONSUMABLE && i.index >= BOOKS_AT && i.index < BOOKS_AT + BOOKS;
		}
		const int part = s.completion(), warps = __builtin_popcount(s.warps);
		const auto of = [&](int n, int all) { return std::to_string(n) + " " + lang::tr("of") + " " + std::to_string(all); };
		struct Bar { const char* name; float part; std::string value; };
		const Bar bars[] = { { "Castle", (float)part / 1000, std::to_string(part / 10) + "." + std::to_string(part % 10) + "%" },
			{ "Items", items ? (float)taken / (float)items : 0, of(taken, items) }, { "Souls", (float)s.soulsOwned() / SOULS, of(s.soulsOwned(), SOULS) },
			{ "Enemies", (float)s.defeated.count() / ENEMIES, of((int)s.defeated.count(), ENEMIES) }, { "Warp rooms", (float)warps / 8, of(warps, 8) } };
		c.box("hero", 12, 58, 300, 176);
		float y = 74;
		for (const Bar& b : bars)
		{
			c.text(b.name, true, 14, 28, y, p.ink, false, 96);
			c.bar(128, y + 4, 90, 10, b.part, b.part >= 1 ? c.good() : p.accent);
			c.textR(b.value, true, 13, 300, y, p.ink, true, 78);
			y += 31;
		}

		c.box("bubble", 12, 242, 300, 174);
		c.text("The ending", true, 15, 26, 254, p.ink, false, 270);
		if (endingShown(d.spoilers))
		{
			y = 280;
			for (const EndingSoul& e : ENDING)
			{
				const int soul = Rom::soulIndex(e.kind, e.number);
				const bool owned = s.souls[(size_t)soul];
				c.fill(28, y + 4, 11, 11, Color::hex(soulColour(e.kind)));
				c.text(rom.souls[(size_t)soul].name, true, 14, 48, y, p.ink, true, 160);
				c.textR(owned ? "owned" : "not owned", false, 13, 300, y + 1, owned ? c.good() : c.warn());
				c.hit(18, y - 3, 288, 24, [this, soul] { openSoul(soul); });
				y += 24;
			}
			c.wrap("Have all three equipped when Graham falls: the story goes on.", 12, 26, 358, 274, 3, p.muted);
		}
		else
		{
			const float h = c.wrap("There is more than one. Three ancient books in the castle tell how to get the best.", 13, 26, 282, 274, 4, p.muted);
			c.text(std::string(lang::tr("Books found:")) + " " + of(books, BOOKS), true, 14, 26, 292 + h, p.ink, true, 274);
		}

		bossList(320, 58, 308, 358);
	}
}
