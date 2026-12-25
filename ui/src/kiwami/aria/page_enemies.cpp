// banana-ui (kiwami): the Aria of Sorrow companion's Enemies: the bestiary, and one of them: its HP, what it is weak to
// and resists, what it leaves and how often, and where it is. In a boss's fight the page comes up by itself with the
// boss's HP; outside one, the enemy last hit shows.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>

namespace banana::kiwami::aria
{
	namespace
	{
		struct Attribute { uint16_t bit; const char* name; uint32_t colour; };
		constexpr Attribute ATTRIBUTES[] = { { ATTR_SLASH, "Slash", 0xc8c8d0 }, { ATTR_FIRE, "Fire", 0xe8744a }, { ATTR_WATER, "Water", 0x5a96e8 },
			{ ATTR_THUNDER, "Thunder", 0xe8c048 }, { ATTR_DARK, "Dark", 0x7468a8 }, { ATTR_HOLY, "Holy", 0xf0e0a0 }, { ATTR_POISON, "Poison", 0xa868d0 },
			{ ATTR_CURSE, "Curse", 0x8858a0 }, { ATTR_PETRIFY, "Stone", 0x98a088 } };
		constexpr float ROW = 35;

		int hpOf(const Foe& f) { return f.hp < 0x8000 ? f.hp : 0; }		// (it is under 0 when the last hit was more than was left)
		const Foe* find(const State& s, const Foe& f)
		{
			for (const Foe& o : s.foes) if (o.slot == f.slot && o.enemy == f.enemy) return &o;
			return nullptr;
		}
	}

	bool Pages::wantsEnemies() const { return playing() && (page == Page::ENEMIES || page == Page::RUSH || d.state->bossFight); }

	void Pages::openEnemy(int enemy)
	{
		show(Page::ENEMIES);
		enemyPicked = enemy;
		enemyFollow = false;
		rowShown(enemy);
	}
	void Pages::rowShown(int enemy) { c.setList(list(Page::ENEMIES, 0), std::max(0.0f, ROW * (float)(enemy - 4))); }

	// the enemy of the moment, from the last two states. True: another one, or its HP is different
	bool Pages::followFoes(const State* was, const State& s)
	{
		const std::optional<Foe> before = foe;
		const bool same = was && was->room == s.room && was->mode == s.mode;
		if (s.bossFight)
		{
			const Foe* b = bossFoe(s, *d.rom);
			foe = b ? std::optional<Foe>(*b) : std::nullopt;
		}
		else
		{
			const Foe* now = foe && same ? find(s, *foe) : nullptr;
			foe = now ? std::optional<Foe>(*now) : std::nullopt;
			if (same)
				for (const Foe& f : s.foes)
					if (const Foe* o = find(*was, f); o && hpOf(f) < hpOf(*o)) foe = f;
		}
		if (foe && enemyFollow && enemyPicked != foe->enemy)
		{
			enemyPicked = foe->enemy;
			rowShown(enemyPicked);
		}
		return !(foe == before);
	}

	// a boss's fight shows it, and its end what was there before, unless another page was picked meanwhile
	bool Pages::followFight(bool was, bool is)
	{
		if (was == is) return false;
		if (is)
		{
			beforeFight = Before{ page, roomOpen, nowArea };
			page = Page::ENEMIES;
			enemyFollow = true;
		}
		else
		{
			if (!beforeFight) return false;
			page = beforeFight->page; roomOpen = beforeFight->room; nowArea = beforeFight->area;
			if (roomOpen >= 0 && !canOpen(roomOpen)) roomOpen = -1;
			beforeFight.reset();
			// (a state of another mode loaded in the fight, with other pages: its first one)
			const std::vector<Tab>& ts = tabs(playing() ? d.state->mode : Mode::WAITING);
			if (!ts.empty() && std::none_of(ts.begin(), ts.end(), [&](const Tab& t) { return t.page == page; })) show(ts[0].page);
		}
		return true;
	}

	void Pages::foeHp(float x, float y, float w, float h)
	{
		const int hp = hpOf(*foe), most = d.rom->enemies[(size_t)foe->enemy].hp;
		const float part = (float)hp / (float)std::max(most, 1);
		c.blocks(x, y, w, h, part, part > 0.5f ? c.good() : part > 0.2f ? c.warn() : c.bad());
		c.text(grouped(hp) + " " + lang::tr("of") + " " + grouped(most) + " HP", true, 14, x, y + h + 6, c.pal().ink, true, 300);
	}

	float Pages::attributes(const char* what, uint16_t bits, float x, float y, float right)
	{
		c.text(what, false, 12, x, y + 2, c.pal().muted, false, 62);
		const float from = x + 68;
		float at = from;
		for (const Attribute& a : ATTRIBUTES)
		{
			if (!(bits & a.bit)) continue;
			if (at + c.measure(a.name, true, 12) + 14 > right) at = from, y += 20;
			at += c.chip(a.name, a.colour, at, y) + 4;
		}
		if (at == from) c.text("Nothing", false, 13, from, y + 1, c.pal().muted, false, 200);
		return y + 24;
	}

	void Pages::enemies()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		const bool live = foe && foe->enemy == enemyPicked;
		const std::string count = std::to_string(s.defeated.count()) + " " + lang::tr("of") + " " + std::to_string(ENEMIES) + " " + lang::tr("enemies beaten");
		if (s.bossFight && foe) header(std::string(lang::tr("Fighting")) + " " + rom.enemies[(size_t)foe->enemy].name, count, true);
		else header(s.bossFight ? "A boss fight" : "Enemies", count);

		c.box("bubble", 12, 58, 196, 358);
		const int id = list(Page::ENEMIES, 0);
		float y = c.beginList(id, 16, 67, 190, 340, ROW * (float)ENEMIES);
		for (int i = 0; i < ENEMIES; i++, y += ROW)
		{
			if (c.visible(y, ROW))
			{
				const bool on = i == enemyPicked;
				if (on) c.box("pick", 18, y, 178, 33);
				const std::string label = enemyLabel(i, s, rom, d.spoilers);
				c.text(label, true, 14, 28, y + 8, on ? p.onPick : s.defeated[(size_t)i] ? p.ink : p.muted, true, 160);
			}
			c.hit(18, y, 178, ROW, [this, i] { enemyPicked = i; enemyFollow = false; });
		}
		c.endList(id);

		c.box("hero", 216, 58, 412, 358);
		if (s.bossFight && enemyFollow && !foe) { c.text("Looking who it is with...", false, 14, 232, 76, p.muted, false, 370); return; }
		const Enemy& e = rom.enemies[(size_t)enemyPicked];
		const std::string label = enemyLabel(enemyPicked, s, rom, d.spoilers);
		const bool known = label != UNKNOWN;
		c.text(label, true, c.fitting(label, true, 20, 220, true), 232, 72, p.ink, true, 220);
		const auto fact = [&](const char* what, const std::string& value)
		{
			if (value.empty()) return;
			c.text(what, false, 12, 232, y + 1, p.muted, false, 88);
			c.text(value, true, 14, 324, y, p.ink, true, 290);
			y += 21;
		};
		if (!known)
		{
			c.wrap("Not met yet: what it is shows once you have fought it.", 14, 232, 104, 376, 3, p.muted);
			y = 160;
			fact("Where", areasOf(e.rooms));
			return;
		}
		c.textR(std::string(lang::tr("Attack")) + " " + std::to_string(e.attack) + ", " + lang::tr("defense") + " " + std::to_string(e.defense), false, 13, 612, 77, p.muted, true, 156);
		if (live) foeHp(232, 102, 380, 12);
		else c.text(grouped(e.hp) + " HP", true, 14, 232, 104, p.ink, true, 300);

		y = live ? 146 : 130;
		y = attributes("Weak to", e.weak, 232, y, 616);
		y = attributes("Resists", e.resist, 232, y, 616);

		if (s.mode == Mode::CASTLE || s.mode == Mode::REALM)	// (nothing is left for Julius, nor in Boss Rush)
		{
			c.text("Leaves", true, 15, 232, y + 2, p.ink, false, 200);
			c.textR(grouped(e.exp) + " " + lang::tr("experience"), false, 13, 612, y + 4, p.muted, true, 180);
			y += 25;
			const auto row = [&](uint32_t colour, const std::string& name, const std::string& state, const std::string& odds, std::function<void()> act)
			{
				c.box("slot", 228, y, 388, 30);
				c.fill(238, y + 8, 13, 13, Color::hex(colour));
				const float w = c.textR(odds, true, 13, 606, y + 7, c.good(), true, 90);
				c.text(name, true, 14, 260, y + 6, p.ink, true, 196);
				c.text(state, false, 12, 462, y + 8, p.muted, true, 138 - w);
				if (act) c.hit(228, y, 388, 32, std::move(act));
				y += 32;
			};
			if (e.soul >= 0)
			{
				const Soul& u = rom.souls[(size_t)e.soul];
				const int many = s.souls[(size_t)e.soul];
				row(soulColour(u.kind), u.name + ", " + lang::tr("a soul"), many ? "x" + std::to_string(many) : lang::tr("not owned"),
					chance(soulOdds(e, s.stats[3], many > 0, s.accessory == SOUL_EATER_RING, s.hard)), [this, soul = e.soul] { openSoul(soul); });
			}
			for (int k = 0; k < 2; k++)
			{
				const Item* it = e.drop[k] < 0 ? nullptr : rom.itemByNumber(e.drop[k]);
				if (!it) continue;
				const bool had = s.dropped[k][(size_t)enemyPicked];
				const ItemKind kind = Rom::kindByNumber(e.drop[k]);
				const int index = e.drop[k] - (kind == CONSUMABLE ? 0 : kind == WEAPON ? CONSUMABLES : CONSUMABLES + WEAPONS);
				const char* what = kind == WEAPON ? "Weapon" : kind == CONSUMABLE ? "Item" : index < ARMORS ? "Armor" : "Accessory";
				row(itemColour(kind, index), had || d.spoilers == Spoilers::ALL ? it->name : lang::tr(what), lang::tr(had ? "had before" : "not had yet"),
					chance(dropOdds(e, k, s.stats[3], s.accessory == RARE_RING)), nullptr);
			}
			if (e.soul < 0 && e.drop[0] < 0 && e.drop[1] < 0) c.text("No soul and no items", false, 13, 232, y, p.muted, false, 300), y += 22;
			y += 4;
		}
		fact("Where", areasOf(e.rooms));
		fact("Beaten before", lang::tr(beaten(enemyPicked, s) ? "Yes" : "No"));
	}
}
