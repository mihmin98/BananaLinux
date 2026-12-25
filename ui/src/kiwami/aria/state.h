#pragma once
// banana-ui (kiwami): what the Aria of Sorrow companion knows of the game being played, made anew from every set of
// memory reads (reader.h), so that a loaded state, another save slot or a sleep leaves nothing of before; and the odds
// of a soul.
#include "reader.h"
#include "rom.h"
#include <array>
#include <bitset>
#include <vector>

namespace banana::kiwami::aria
{
	enum class Mode : uint8_t { WAITING, CASTLE, REALM, JULIUS, BOSS_RUSH };	// (waiting: no game under way)

	// the castle's bosses: their bit in State::bosses, and Rom::enemies' index. (Minotaur and Man-Eater have a bit too,
	// and are bosses in Boss Rush alone.)
	struct Boss { uint8_t bit, enemy; };
	constexpr int BOSSES = 11;

	// an enemy in the room, from its slot of the game's memory
	struct Foe
	{
		int slot = 0, enemy = 0;	// (Rom::enemies' index)
		int hp = 0;
		bool operator==(const Foe& o) const { return slot == o.slot && enemy == o.enemy && hp == o.hp; }
	};

	struct State
	{
		Mode mode = Mode::WAITING;
		int room = -1;				// Rom::rooms' index; -1 in Boss Rush
		int cellX = 0, cellY = 0;	// where the player is on the map
		int x = 0, y = 0;			// and in the room, in px: their feet
		bool hard = false, bossFight = false;
		uint32_t frames = 0, bestFrames = 0;	// Boss Rush's time so far (read with the slots) and best time; 0 in the other modes
		std::array<uint64_t, CASTLE_H> visited{};	// a bit for each cell of the map's rows
		std::bitset<256> flags;		// the game's own: walls 0 to 12 broken, blocks, switches
		std::bitset<192> taken;		// the items picked up (Placed::flag)
		uint8_t warps = 0;			// the warp rooms found, in the game's order
		uint16_t bosses = 0;		// beaten

		int level = 0, hp = 0, mp = 0, maxHp = 0, maxMp = 0;
		uint32_t exp = 0, gold = 0;
		int attack = 0, defense = 0;
		std::array<int, 4> stats{};	// STR CON INT LCK, with the equipment
		uint8_t status = 0;			// 1 poison, 2 curse, 4 stone
		int weapon = -1, armor = -1, accessory = -1;	// in their tables (the accessory in the armor's), -1 none
		std::array<int, 3> equipped{ -1, -1, -1 };	// Rom::souls' index: bullet, guardian, enchanted
		std::array<uint8_t, CONSUMABLES> items{};
		std::array<uint8_t, WEAPONS> weapons{};
		std::array<uint8_t, ARMORS + ACCESSORIES> armors{};
		std::array<uint8_t, SOULS> souls{};		// how many of each are owned
		std::bitset<ENEMIES> defeated, dropped[2];	// enemies beaten once, and the drops had from them
		std::vector<Foe> foes;		// only when their slots were read

		bool operator==(const State& o) const;
		bool operator!=(const State& o) const { return !(*this == o); }

		bool seen(int x, int y) const { return x >= 0 && x < MAP_W && y >= 0 && y < CASTLE_H && visited[(size_t)y] >> x & 1; }
		int cells() const;			// visited
		int completion() const { return cells() * 1000 / 848; }	// in tenths of a percent, as the game counts it
		int soulsOwned() const;		// different ones
		bool owns(SoulKind k, int number) const { const int i = Rom::soulIndex(k, number); return i >= 0 && souls[(size_t)i]; }
		// an item is in this game's castle: not a hard mode one in a normal game, nor the Chaos Ring before every soul
		bool there(const Placed& p) const { return p.when == When::ALWAYS || (p.when == When::HARD ? hard : soulsOwned() == SOULS); }
	};

	State parse(const Memory& m, const Rom& rom);

	// who a boss fight is with: the castle's boss, or else the enemy with the most HP by its table; null when none is read.
	// (One of several slots, as Legion's parts, is told by the slot with the most left.)
	const Foe* bossFoe(const State& s, const Rom& rom);

	constexpr int MAX_LEVEL = 99;
	uint32_t expForLevel(int level);				// the experience a level starts at

	const std::array<Boss, BOSSES>& bosses();		// about the order they are met in

	// the chance of a soul from an enemy: hits in range. 0 in 1 for one that has none, 1 in 1 for a boss that always
	// leaves it
	struct Odds { int hits = 0, range = 1; };
	Odds soulOdds(const Enemy& e, int luck, bool owned, bool ring, bool hard);
	constexpr int SOUL_EATER_RING = 40, RARE_RING = 39;	// in the armor's table
	// and of the item it can leave (0 or 1: Enemy::drop), when it left no soul
	Odds dropOdds(const Enemy& e, int which, int luck, bool rareRing);
	int kills(const Odds& o);						// on average, rounded up; 0 when there is no chance
}
