#pragma once
// banana-ui (kiwami): what can be got now in Aria of Sorrow, with the souls owned and the story so far. The rules
// (/usr/share/banana/companions/aria/rules.txt, made on a PC from the ROM by kiwami/tools/aria-rules.sh) say for every
// way into a room which ways, items and switches it leads to, and which souls that needs; following them from where the
// player has been is all that is done here, no movement is worked out on the handheld.
#include "rom.h"
#include "state.h"
#include <memory>
#include <string>
#include <vector>

namespace banana::kiwami::aria
{
	// the souls a way needs, as the file has them: bits 0 to 3 slide, double jump, kick, high jump; bits 4 to 7 the
	// guardian soul (0 none, 1 Flying Armor, 2 Giant Bat, 3 Black Panther, 4 one of Devil, Manticore and Curly) times 3,
	// plus the enchanted soul (0 none, 1 Undine, 2 Skula)
	using Needs = uint8_t;
	enum : uint8_t { EQUIP_FLYING_ARMOR = 1, EQUIP_GIANT_BAT = 2, EQUIP_BLACK_PANTHER = 4, EQUIP_CHARGE = 8, EQUIP_UNDINE = 0x10, EQUIP_SKULA = 0x20 };
	uint8_t equipOf(Needs n);					// what of it has to be equipped, EQUIP_*
	std::vector<int> equipSouls(uint8_t equip, const State& s);	// Rom::souls' indices of these, the player's own of a choice

	struct Reach
	{
		std::vector<char> rooms;			// Rom::rooms: come into (a room its boss still holds too)
		std::vector<char> held;				// of these, the ones held by a boss not beaten: what is in them doesn't count
		struct Got { bool reached = false; uint8_t equip = 0; int wall = -1; };	// EQUIP_* on the way; the unbroken wall first gone through
		std::vector<Got> items;				// Rom::placed
		uint16_t bosses = 0;				// not beaten, and their room can be entered: bits as State::bosses
	};

	class Rules
	{
	public:
		// null with why when the file can't be used: not there, another format, made from another ROM (sha1: the one it
		// has to be), or naming what the ROM doesn't have
		static std::shared_ptr<const Rules> load(const std::string& path, const std::string& sha1, const Rom& rom, std::string* why);
		Reach reach(const State& s) const;

	private:
		struct Gate { char type = 0; int value = 0; };	// B a boss (a mask) holds the whole room, A an ability soul lets through it;
														// of a place in it: D a boss (a mask), W a breakable wall, F a flag
		struct Target { char type; bool open; int to; uint32_t from, count; };	// w a way, i an item, k the gate's key; needs[from]...
		struct Way { int room; uint32_t from, count; int cellFrom, cellTo; };	// targets[from]...; the map cells it joins, -1 none
		std::vector<Gate> gates;			// Rom::rooms
		std::vector<Way> ways;				// the first is where a new game starts
		std::vector<Target> targets;
		std::vector<Needs> needs;
		size_t items = 0;
	};

	// Now's lists
	struct Now
	{
		struct Item { int placed; uint8_t equip; int wall; };	// Rom::placed; EQUIP_*; behind this unbroken wall, or -1
		struct Hunt { int soul, enemy, room; Odds odds; };		// Rom::souls, enemies; a room it is in
		std::vector<Item> items;		// ability souls, movement souls, other souls, gear, the rest
		std::vector<Hunt> souls;		// not owned, the best odds first
		std::vector<Boss> bosses;		// within reach
		std::array<int, AREAS> itemsIn{}, soulsIn{};
	};
	Now now(const Reach& r, const State& s, const Rom& rom);
	// anything reach() or now() depend on is different
	bool nowChanged(const State& a, const State& b);
}
