// banana-ui (kiwami): the Aria of Sorrow companion's Gear page: Soma's stats and what is equipped on the left, all that
// is owned on the right.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>

namespace banana::kiwami::aria
{
	namespace
	{
		const char* const STATS[4] = { "STR", "CON", "INT", "LCK" };

		// what wearing it changes: "+38 ATK", "+2 DEF, +4 STR"
		std::string changes(const Item& i)
		{
			std::string t;
			const auto add = [&](int n, const char* what)
			{
				if (n) t += (t.empty() ? "" : ", ") + std::string(n > 0 ? "+" : "") + std::to_string(n) + " " + lang::tr(what);
			};
			add(i.attack, "ATK");
			add(i.defense, "DEF");
			for (size_t k = 0; k < 4; k++) add(i.stats[k], STATS[k]);
			return t;
		}
	}

	void Pages::gear()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		header(s.mode == Mode::JULIUS ? "Julius" : "Soma", lang::tr("Level") + " " + std::to_string(s.level) + ", " + grouped(s.gold) + " " + lang::tr("gold"));

		c.box("hero", 12, 58, 300, 358);
		const auto meter = [&](const char* name, float y, float part, const Color& colour, const std::string& value)
		{
			c.text(name, false, 13, 28, y, p.muted, false, 38);
			c.bar(66, y + 4, 128, 10, part, colour);
			c.textR(value, true, 13, 300, y - 1, p.ink, true, 100);
		};
		const auto of = [](int n, int most) { return most > 0 ? (float)n / (float)most : 0; };
		meter("HP", 72, of(s.hp, s.maxHp), s.hp * 5 > s.maxHp ? s.hp * 2 > s.maxHp ? c.good() : c.warn() : c.bad(), grouped(s.hp) + " / " + grouped(s.maxHp));
		meter("MP", 92, of(s.mp, s.maxMp), Color::hex(0x58a8f8), grouped(s.mp) + " / " + grouped(s.maxMp));
		const uint32_t from = expForLevel(s.level), to = expForLevel(s.level + 1);
		const uint32_t in = s.exp > from ? s.exp - from : 0;
		meter("Exp", 112, s.level >= MAX_LEVEL ? 1 : of((int)in, (int)(to - from)), p.accent,
			s.level >= MAX_LEVEL ? grouped(s.exp) : grouped(to > s.exp ? to - s.exp : 0) + " " + lang::tr("left"));

		const std::pair<const char*, int> stats[6] = { { "ATK", s.attack }, { "DEF", s.defense }, { STATS[0], s.stats[0] }, { STATS[1], s.stats[1] },
			{ STATS[2], s.stats[2] }, { STATS[3], s.stats[3] } };
		for (int i = 0; i < 6; i++)
		{
			const float x = 28 + (float)(i % 3) * 92, y = 138 + (float)(i / 3) * 24;
			c.text(stats[i].first, false, 12, x, y + 2, p.muted, false, 34);
			c.text(std::to_string(stats[i].second), true, 15, x + 36, y, p.ink, true, 50);
		}

		// what is equipped
		struct Slot { const char* what; std::string name; uint32_t colour; };
		const auto item = [&](int kind, int n) { const Item* i = n < 0 ? nullptr : rom.item((uint8_t)kind, n); return i ? i->name : std::string(); };
		const auto soul = [&](int k) { const int n = s.equipped[(size_t)k]; return n < 0 ? std::string() : rom.souls[(size_t)n].name; };
		const Slot slots[6] = {
			{ "Weapon", item(WEAPON, s.weapon), itemColour(WEAPON, 0) }, { "Armor", item(ARMOR, s.armor), itemColour(ARMOR, 0) },
			{ "Accessory", item(ARMOR, s.accessory), itemColour(ARMOR, ARMORS) }, { "Bullet", soul(BULLET), soulColour(BULLET) },
			{ "Guardian", soul(GUARDIAN), soulColour(GUARDIAN) }, { "Enchanted", soul(ENCHANTED), soulColour(ENCHANTED) } };
		for (int i = 0; i < 6; i++)
		{
			const float y = 193 + (float)i * 36;
			c.box("slot", 20, y, 284, 33);
			c.fill(30, y + 9, 14, 14, Color::hex(slots[i].colour));
			c.text(slots[i].what, false, 12, 54, y + 9, p.muted, false, 72);
			if (slots[i].name.empty()) c.text("Nothing", false, 14, 130, y + 7, p.muted, false, 164);
			else c.text(slots[i].name, true, 14, 130, y + 7, p.ink, true, 164);
		}

		// what is owned
		struct Row { std::string name, value; bool worn; };
		std::vector<Row> rows;
		const auto owned = [&](const auto& counts, int first, int last)
		{
			return (int)std::count_if(counts.begin() + first, counts.begin() + last, [](uint8_t n) { return n > 0; });
		};
		const int counts[3] = { owned(s.weapons, 0, WEAPONS), owned(s.armors, 0, ARMORS + ACCESSORIES), owned(s.items, 0, CONSUMABLES) };
		const auto many = [](int n) { return n > 1 ? " x" + std::to_string(n) : std::string(); };
		if (gearTab == 0)
		{
			for (int i = 0; i < WEAPONS; i++)
				if (const Item* w = rom.item(WEAPON, i); w && s.weapons[(size_t)i])
					rows.push_back({ w->name + many(s.weapons[(size_t)i]), "+" + std::to_string(w->attack) + " " + lang::tr("ATK"), i == s.weapon });
		}
		else if (gearTab == 1)
		{
			for (int i = 0; i < ARMORS + ACCESSORIES; i++)
				if (const Item* a = rom.item(ARMOR, i); a && s.armors[(size_t)i])
					rows.push_back({ a->name + many(s.armors[(size_t)i]), changes(*a), i == s.armor || i == s.accessory });
		}
		else
			for (int i = 0; i < CONSUMABLES; i++)
				if (const Item* o = rom.item(CONSUMABLE, i); o && s.items[(size_t)i]) rows.push_back({ o->name, "x" + std::to_string(s.items[(size_t)i]), false });
		std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.worn > b.worn; });

		c.box("bubble", 320, 58, 308, 358);
		const char* const NAMES[3] = { "Weapons", "Armor", "Items" };
		for (int i = 0; i < 3; i++)
			c.button(lang::tr(NAMES[i]) + " " + std::to_string(counts[i]), gearTab == i, 328 + (float)i * 98, 68, 95, 32, [this, i] { gearTab = i; c.setList(list(Page::GEAR, 0), 0); });
		if (rows.empty()) { c.textC("None yet", false, 14, 474, 230, p.muted); return; }
		const int id = list(Page::GEAR, 0);
		float y = c.beginList(id, 326, 107, 298, 299, 37 * (float)rows.size());
		for (const Row& r : rows)
		{
			c.box("slot", 328, y + 1, 284, 34);
			const std::string value = r.worn ? lang::tr("worn") + (r.value.empty() ? "" : ", " + r.value) : r.value;
			const float w = c.textR(value, false, 12, 602, y + 10, p.muted, true, 150);
			c.text(r.name, true, 14, 340, y + 9, r.worn ? c.accent() : p.ink, true, 252 - w);
			y += 37;
		}
		c.endList(id);
	}
}
