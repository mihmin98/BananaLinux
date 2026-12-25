#pragma once
// banana-ui (kiwami): what the Aria of Sorrow companion's pages may name. With spoilers hidden, what the player hasn't
// come to yet is told only as far as the game itself would: an item that isn't taken by its kind (its area is the
// page's to add), an enemy never beaten, its soul and a boss as "???", a breakable wall not at all, nor which souls the
// ending needs. With Show everything all of it is named.
#include "state.h"
#include <algorithm>
#include <string>

namespace banana::kiwami::aria
{
	enum class Spoilers : uint8_t { HIDDEN, ALL };
	constexpr char UNKNOWN[] = "???";

	// what an item is, without which one
	inline const char* itemKind(const Placed& p)
	{
		if (p.isSoul) return p.kind == ABILITY ? "Ability soul" : "Soul";
		if (p.kind == GOLD) return "Gold";
		if (p.kind == WEAPON) return "Weapon";
		if (p.kind == ARMOR) return p.index < ARMORS ? "Armor" : "Accessory";
		return "Item";
	}
	inline std::string itemName(const Placed& p, const Rom& rom)
	{
		if (p.isSoul) { const int s = Rom::soulIndex((SoulKind)p.kind, p.index); return s < 0 ? UNKNOWN : rom.souls[(size_t)s].name; }
		if (p.kind == GOLD) return std::to_string(goldAmount(p.index)) + " gold";
		const Item* i = rom.item(p.kind, p.index);
		return i ? i->name : UNKNOWN;
	}
	inline std::string itemLabel(const Placed& p, const State& s, const Rom& rom, Spoilers sp)
	{
		return sp == Spoilers::ALL || s.taken[(size_t)p.flag] ? itemName(p, rom) : itemKind(p);
	}

	// (a boss by the castle's own bit too: Julius' kills don't set the bestiary's flag)
	inline bool beaten(int enemy, const State& s)
	{
		return s.defeated[(size_t)enemy] ||
			std::any_of(bosses().begin(), bosses().end(), [&](const Boss& b) { return b.enemy == enemy && (s.bosses >> b.bit & 1); });
	}
	// beaten once, had its soul from, or in front of the player
	inline bool met(int enemy, const State& s, const Rom& rom)
	{
		const Enemy& e = rom.enemies[(size_t)enemy];
		return beaten(enemy, s) || (e.soul >= 0 && s.souls[(size_t)e.soul]) ||
			std::any_of(s.foes.begin(), s.foes.end(), [&](const Foe& f) { return f.enemy == enemy; });
	}
	inline std::string enemyLabel(int enemy, const State& s, const Rom& rom, Spoilers sp)
	{
		return sp == Spoilers::ALL || met(enemy, s, rom) ? rom.enemies[(size_t)enemy].name : UNKNOWN;
	}
	inline std::string soulLabel(int soul, const State& s, const Rom& rom, Spoilers sp)
	{
		const Soul& u = rom.souls[(size_t)soul];
		const bool known = s.souls[(size_t)soul] || std::any_of(u.enemies.begin(), u.enemies.end(), [&](int e) { return met(e, s, rom); });
		return sp == Spoilers::ALL || known ? u.name : UNKNOWN;
	}
	inline std::string bossLabel(const Boss& b, const State& s, const Rom& rom, Spoilers sp)
	{
		return enemyLabel(b.enemy, s, rom, sp);
	}
	inline bool wallShown(int wall, const State& s, Spoilers sp) { return sp == Spoilers::ALL || s.flags[(size_t)wall]; }
	inline bool endingShown(Spoilers sp) { return sp == Spoilers::ALL; }
}
