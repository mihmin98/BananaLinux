// banana-ui (kiwami): the Aria of Sorrow companion's Souls: the 120 by colour with how many are owned, and the one
// picked: what it does, who leaves it and where, and the odds with what is worn now, with the Soul Eater Ring, and for
// another one.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>

namespace banana::kiwami::aria
{
	static const char* const KINDS[SOUL_KINDS] = { "Bullet", "Guardian", "Enchanted", "Ability" };

	void Pages::openSoul(int soul)
	{
		show(Page::SOULS);
		soulPicked = soul;
		soulKind = d.rom->souls[(size_t)soul].kind;
		// (the row within what shows of the list)
		c.setList(list(Page::SOULS, 0), std::max(0.0f, 34 * (float)(d.rom->souls[(size_t)soul].number - 4)));
	}

	// areas, each once: "The Arena, Study"
	std::string Pages::areasOf(const std::vector<int>& rooms) const
	{
		std::string t;
		std::array<bool, AREAS> told{};
		for (int r : rooms)
		{
			const int a = d.rom->rooms[(size_t)r].area;
			if (!told[(size_t)a]) t += (t.empty() ? "" : ", ") + std::string(lang::tr(areaName(a)));
			told[(size_t)a] = true;
		}
		return t;
	}

	// a room that may be told goes before one whose area alone may, then one within reach. A room is told once it was been
	// in and what is there is known, or where everything is shown. (Worked out at the tap: Souls isn't drawn again for a
	// room visited)
	void Pages::soulOnMap(int soul)
	{
		const State& s = *d.state;
		const Soul& u = d.rom->souls[(size_t)soul];
		int room = -1, worth = -1;
		bool exact = false;
		const auto offer = [&](int r, bool there)
		{
			const bool told = d.spoilers == Spoilers::ALL || (there && (r == s.room || roomSeen(r)));
			const int w = told * 2 + (d.reach && d.reach->rooms[(size_t)r]);
			if (w > worth) worth = w, room = r, exact = told;
		};
		if (u.placed >= 0 && d.rom->placed[(size_t)u.placed].room >= 0) offer(d.rom->placed[(size_t)u.placed].room, s.souls[(size_t)soul] > 0);
		for (int e : u.enemies)
			for (int r : d.rom->enemies[(size_t)e].rooms) offer(r, met(e, s, *d.rom));
		showOnMap(room, exact);
	}

	void Pages::souls()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		header("Souls", std::to_string(s.soulsOwned()) + " " + lang::tr("of") + " " + std::to_string(SOULS));

		// the colours
		for (int k = 0; k < SOUL_KINDS; k++)
		{
			int owned = 0;
			for (int n = 0; n < SOULS_OF[k]; n++) owned += s.owns((SoulKind)k, n);
			const float x = 12 + (float)k * 50;
			const bool on = k == soulKind;
			c.box(on ? "pick" : "slot", x, 58, 47, 36);
			c.fill(x + 19, 64, 9, 9, Color::hex(soulColour(k)));
			c.textC(std::to_string(owned) + "/" + std::to_string(SOULS_OF[k]), true, 11, x + 23.5f, 76, on ? p.onPick : p.ink, true, 43);
			c.hit(x - 1, 54, 50, 44, [this, k] { soulKind = k; soulPicked = Rom::soulIndex((SoulKind)k, 0); c.setList(list(Page::SOULS, 0), 0); });
		}
		c.box("bubble", 12, 100, 200, 316);
		const int id = list(Page::SOULS, 0);
		float y = c.beginList(id, 16, 109, 194, 298, 34 * (float)SOULS_OF[soulKind]);
		for (int n = 0; n < SOULS_OF[soulKind]; n++, y += 34)
		{
			const int i = Rom::soulIndex((SoulKind)soulKind, n);
			const int many = s.souls[(size_t)i];
			if (c.visible(y, 34))
			{
				const bool on = i == soulPicked;
				if (on) c.box("pick", 18, y, 182, 32);
				const Color ink = on ? p.onPick : many ? p.ink : p.muted;
				const float w = c.textR(many ? "x" + std::to_string(many) : "-", true, 13, 192, y + 8, ink, true);
				c.text(soulLabel(i, s, rom, d.spoilers), true, 14, 28, y + 7, ink, true, 156 - w);
			}
			c.hit(18, y, 182, 34, [this, i] { soulPicked = i; });
		}
		c.endList(id);

		// the one picked
		const Soul& u = rom.souls[(size_t)soulPicked];
		const std::string label = soulLabel(soulPicked, s, rom, d.spoilers);
		const bool known = label != UNKNOWN;
		const int many = s.souls[(size_t)soulPicked];
		c.box("hero", 220, 58, 408, 358);
		c.textR(many ? std::string(lang::tr("Owned:")) + " " + std::to_string(many) : lang::tr("Not owned"), true, 13, 612, 76, many ? c.good() : c.warn(), true, 120);
		c.text(label, true, c.fitting(label, true, 20, 250, true), 236, 72, p.ink, true, 250);
		c.chip(KINDS[u.kind], soulColour(u.kind), 236, 100);
		if (known) c.wrap(u.text, 14, 236, 126, 376, 2, p.ink, true);
		else c.wrap(u.placed >= 0 ? "What it does shows once you have it." : "What it does shows once its enemy was met.", 14, 236, 126, 376, 2, p.muted);

		y = 176;
		const auto fact = [&](const char* what, const std::string& value)
		{
			if (value.empty()) return;
			c.text(what, false, 12, 236, y + 1, p.muted, false, 60);
			c.text(value, true, 14, 300, y, p.ink, true, 312);
			y += 22;
		};
		std::string from;
		std::vector<int> rooms;
		if (u.placed >= 0)
		{
			const int r = rom.placed[(size_t)u.placed].room;
			if (r >= 0) rooms.push_back(r);
		}
		for (int e : u.enemies)
		{
			const std::string name = enemyLabel(e, s, rom, d.spoilers);
			if (name != UNKNOWN || from.empty()) from += (from.empty() ? "" : ", ") + name;
			for (int r : rom.enemies[(size_t)e].rooms) rooms.push_back(r);
		}
		fact("From", from);
		fact("Where", areasOf(rooms));
		if (known && u.mp) fact("MP", std::to_string(u.mp) + (u.kind == GUARDIAN ? std::string(" ") + lang::tr("a second") : ""));

		if (u.placed >= 0)
			c.wrap(many ? "It lay in the castle: no enemy leaves it." : "It lies in the castle: no enemy leaves it.", 14, 236, 258, 376, 3, p.muted);
		else if (!u.enemies.empty())
		{
			c.text("Chance a kill", true, 15, 236, 250, p.ink, false, 376);
			const Enemy& e = rom.enemies[(size_t)u.enemies[0]];
			const bool ring = s.accessory == SOUL_EATER_RING;
			const Item* worn = rom.item(ARMOR, SOUL_EATER_RING);
			const auto odds = [&](bool owned, bool with) { return soulOdds(e, s.stats[3], owned, with, s.hard); };
			y = 276;
			const auto row = [&](const std::string& what, const Odds& o, const Color& colour)
			{
				c.text(what, false, 13, 236, y, p.muted, true, 160);
				c.bar(400, y + 4, 140, 10, (float)o.hits / (float)std::max(o.range, 1), colour);
				c.textR(chance(o), true, 14, 612, y - 1, colour, true, 68);
				y += 24;
			};
			row(lang::tr(many ? "Another one, now" : "Now"), odds(many > 0, ring), c.good());
			if (!ring && worn) row(worn->name + " " + lang::tr("worn"), odds(many > 0, true), c.good());
			if (!many) row(lang::tr("For a second one"), odds(true, ring), c.warn());
		}
		if (!rooms.empty()) c.button("Show on the map", true, 236, 364, 180, 36, [this, soul = soulPicked] { soulOnMap(soul); });
		if (!u.enemies.empty()) c.button("The enemy", false, 424, 364, 188, 36, [this, enemy = u.enemies[0]] { openEnemy(enemy); });
	}
}
