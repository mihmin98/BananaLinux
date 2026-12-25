// banana-ui (kiwami): the Aria of Sorrow companion's reading of the game's memory (state.h). The layout is the USA
// release's, from the MIT decompilation NOTICE names.
#include "state.h"
#include <algorithm>
#include <tuple>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr int IN_GAME = 4;			// the game's mode, title screen and menus being others
		constexpr uint32_t BOSS_FIGHT = 2;
		constexpr uint8_t NOTHING = 0xFF;	// an empty equipment slot

		uint8_t half(const Memory& m, uint32_t a, int i) { return m.u8(a + (uint32_t)i / 2) >> (i & 1 ? 4 : 0) & 15; }
		int slotOf(uint8_t v, int n) { return v != NOTHING && v < n ? v : -1; }
	}

	State parse(const Memory& m, const Rom& rom)
	{
		static const Room NOWHERE;
		State s;
		const int area = m.u8(RAM + 0x9E), number = m.u8(RAM + 0x9F);
		const bool bossRush = m.u8(RAM + 0x4CC) & 3;	// (its rooms are its own, in no area's list)
		if (m.u8(RAM + 0x10) != IN_GAME) return s;
		s.room = bossRush ? -1 : rom.room(area, number);
		if (s.room < 0 && !bossRush) return s;
		const Room& room = s.room < 0 ? NOWHERE : rom.rooms[(size_t)s.room];
		s.mode = bossRush ? Mode::BOSS_RUSH : m.u8(RAM + 0x13266) ? Mode::JULIUS : area == REALM ? Mode::REALM : Mode::CASTLE;
		s.hard = m.u8(RAM + 0xA1) >> 4;
		s.bossFight = m.u32(RAM + 0x42C) & BOSS_FIGHT;
		if (s.mode == Mode::BOSS_RUSH)
		{
			// (the slot is another object's until the first fight; the game stops the clock at 0x34BBE, an hour)
			s.frames = m.u32(CLOCK_AT);
			if (s.frames > 0x34BBE) s.frames = 0;
			s.bestFrames = m.u32(RAM + 0xB0);
		}

		// the player's place is on the screen, the camera's in the room, both in 1/65536 px
		const auto place = [&](uint32_t player, uint32_t camera) { return ((int32_t)m.u32(player) >> 16) + ((int32_t)m.u32(camera) >> 16); };
		s.x = place(RAM + 0x1320C, RAM + 0xA098);
		s.y = place(RAM + 0x13210, RAM + 0xA09C);
		s.cellX = room.mapX + std::clamp(s.x >> 8, 0, room.w - 1);
		s.cellY = room.mapY + std::clamp(s.y >> 8, 0, room.h - 1);

		// (two columns of 32 cells; each row has the cells of this run, then all of them)
		for (uint32_t y = 0; y < (uint32_t)CASTLE_H; y++)
			s.visited[y] = m.u32(RAM + 0xB4 + 8 * y + 4) | (uint64_t)m.u32(RAM + 0xB4 + 8 * (CASTLE_H + y) + 4) << 32;
		for (uint32_t i = 0; i < 256; i++) s.flags[i] = m.u8(RAM + 0x33C + i / 8) >> (i & 7) & 1;
		for (uint32_t i = 0; i < 192; i++) s.taken[i] = m.u8(RAM + 0x360 + i / 8) >> (i & 7) & 1;
		s.warps = m.u8(RAM + 0x378);
		s.bosses = m.u16(RAM + 0x37E);

		s.level = m.u8(RAM + 0x13279);
		s.hp = std::max<int>((int16_t)m.u16(RAM + 0x1327A), 0);
		s.mp = std::max<int>((int16_t)m.u16(RAM + 0x1327C), 0);
		s.maxHp = m.u16(RAM + 0x1327E);
		s.maxMp = m.u16(RAM + 0x13280);
		s.exp = m.u32(RAM + 0x1328C);
		s.gold = m.u32(RAM + 0x13290);
		s.attack = (int16_t)m.u16(RAM + 0x131EE);
		s.defense = (int16_t)m.u16(RAM + 0x131F0);
		for (uint32_t i = 0; i < 4; i++) s.stats[i] = (int16_t)m.u16(RAM + 0x131F2 + 2 * i);
		s.status = m.u8(RAM + 0x13270) & 7;
		s.weapon = slotOf(m.u8(RAM + 0x13268), WEAPONS);
		s.armor = slotOf(m.u8(RAM + 0x1326C), ARMORS + ACCESSORIES);
		s.accessory = slotOf(m.u8(RAM + 0x1326D), ARMORS + ACCESSORIES);
		// (an equipped soul's number counts from 1, 0 is none)
		for (int k = 0; k < 3; k++) s.equipped[(size_t)k] = Rom::soulIndex((SoulKind)k, m.u8(RAM + 0x13269 + (uint32_t)k) - 1);
		for (uint32_t i = 0; i < s.items.size(); i++) s.items[i] = m.u8(RAM + 0x13294 + i);
		for (uint32_t i = 0; i < s.weapons.size(); i++) s.weapons[i] = m.u8(RAM + 0x132B4 + i);
		for (uint32_t i = 0; i < s.armors.size(); i++) s.armors[i] = m.u8(RAM + 0x132EF + i);
		// (the souls are in two groups, half a byte for each soul; the abilities have a bit each)
		struct Group { uint32_t at, bytes; };
		constexpr Group GROUPS[3] = { { RAM + 0x1331C, 28 }, { RAM + 0x13354, 13 }, { RAM + 0x1336E, 18 } };
		for (int k = 0, i = 0; k < SOUL_KINDS; k++)
			for (int n = 0; n < SOULS_OF[k]; n++, i++)
				s.souls[(size_t)i] = k == ABILITY ? m.u8(RAM + 0x13396) >> n & 1
					: (uint8_t)(half(m, GROUPS[k].at, n) + half(m, GROUPS[k].at + GROUPS[k].bytes, n));
		for (uint32_t i = 0; i < (uint32_t)ENEMIES; i++)
		{
			s.defeated[i] = m.u8(RAM + 0x133A0 + i / 8) >> (i & 7) & 1;
			for (uint32_t k = 0; k < 2; k++) s.dropped[k][i] = m.u8(RAM + 0x133B0 + 16 * k + i / 8) >> (i & 7) & 1;
		}

		// an enemy's slot runs that enemy's own function; its shots and limbs carry its number too, and run others
		if (m.slots)
			for (uint32_t i = 0; i < (uint32_t)SLOT_COUNT; i++)
			{
				const uint32_t a = SLOTS_AT + (SLOT_FIRST + i) * SLOT_STRIDE;
				const uint32_t update = m.u32(a);
				const int enemy = m.u8(a + 0x36);
				if (!update || enemy >= (int)rom.enemies.size() || rom.enemies[(size_t)enemy].update != update) continue;
				s.foes.push_back({ (int)i, enemy, m.u16(a + 0x34) });
			}
		return s;
	}

	bool State::operator==(const State& o) const
	{
		const auto all = [](const State& s)
		{
			return std::tie(s.mode, s.room, s.cellX, s.cellY, s.x, s.y, s.hard, s.bossFight, s.frames, s.bestFrames, s.visited, s.flags, s.taken, s.warps, s.bosses,
				s.level, s.hp, s.mp, s.maxHp, s.maxMp, s.exp, s.gold, s.attack, s.defense, s.stats, s.status, s.weapon, s.armor, s.accessory, s.equipped,
				s.items, s.weapons, s.armors, s.souls, s.defeated, s.dropped[0], s.dropped[1], s.foes);
		};
		return all(*this) == all(o);
	}

	uint32_t expForLevel(int level) { return level <= 1 ? 0 : (uint32_t)(level * (level + 1) * (3 * level + 8)); }

	int State::cells() const
	{
		int n = 0;
		for (uint64_t r : visited) n += __builtin_popcountll(r);
		return n;
	}

	int State::soulsOwned() const { return (int)std::count_if(souls.begin(), souls.end(), [](uint8_t n) { return n > 0; }); }

	const std::array<Boss, BOSSES>& bosses()
	{
		static const std::array<Boss, BOSSES> B = { { { 11, 0x21 }, { 10, 0x36 }, { 15, 0x3C }, { 12, 0x45 }, { 4, 0x6A }, { 1, 0x6B }, { 5, 0x6C },
			{ 6, 0x6D }, { 2, 0x6E }, { 0, 0x6F }, { 7, 0x70 } } };
		return B;
	}

	const Foe* bossFoe(const State& s, const Rom& rom)
	{
		const auto weight = [&](const Foe& f)
		{
			const bool boss = std::any_of(bosses().begin(), bosses().end(), [&](const Boss& b) { return b.enemy == f.enemy; });
			return std::tuple(boss, rom.enemies[(size_t)f.enemy].hp, f.hp < 0x8000 ? f.hp : 0);
		};
		const Foe* best = nullptr;
		for (const Foe& f : s.foes) if (!best || weight(f) > weight(*best)) best = &f;
		return best;
	}

	// (the second item is picked one time in four, with the Rare Ring three in eight; then it is 4 in its range, or 8)
	Odds dropOdds(const Enemy& e, int which, int luck, bool rareRing)
	{
		if (e.drop[which] < 0) return {};
		const int second = rareRing ? 3 : 2, picked = which ? second : 8 - second;
		return { picked * (rareRing ? 8 : 4), 8 * std::max(e.dropRate[which] * 4 + 16 - (luck >> 4), 16) };
	}

	Odds soulOdds(const Enemy& e, int luck, bool owned, bool ring, bool hard)
	{
		if (e.soul < 0) return {};
		if (!e.soulRate) return { 1, 1 };	// (Headhunter, Death, Legion and Balore: their end leaves it)
		return { (owned ? 3 : hard ? 7 : 6) + (ring ? 8 : 0), std::max(e.soulRate * 8 + 32 - (luck >> 4), 16) };
	}

	int kills(const Odds& o) { return o.hits ? (std::max(o.range, o.hits) + o.hits - 1) / o.hits : 0; }
}
