#pragma once
// banana-ui (kiwami): the tables of the USA release of Castlevania: Aria of Sorrow, read from the player's ROM: the
// rooms with their exits and what is placed in them, the castle map, the items that lie in the castle, the enemies, the
// 120 souls, and the names and descriptions of all of it. Nothing of the game is in the image: the addresses and the
// tables' layouts are here (from an MIT decompilation: NOTICE), and what they hold is the player's own.
// Every read is checked against the ROM's size, so a damaged file gives a reason instead of a crash; the SHA-1
// (romfile.h isUsa) is what says it is this release.
// MIT, as the rest of the fork outside gbpk/.
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace banana::kiwami::aria
{
	constexpr int AREAS = 12, REALM = 11;		// (the Chaotic Realm: not on the game's own map)
	constexpr int MAP_W = 64, MAP_H = 47, CASTLE_H = 40;	// (rows 40 and below are the realm's)
	constexpr int WALLS = 13;					// the breakable walls, game flags 0 to 12
	constexpr int ENEMIES = 113;
	enum SoulKind : uint8_t { BULLET, GUARDIAN, ENCHANTED, ABILITY, SOUL_KINDS };
	constexpr int SOULS_OF[SOUL_KINDS] = { 55, 24, 35, 6 };
	constexpr int SOULS = 55 + 24 + 35 + 6;
	// an item's table, as the room lists and the inventories name it
	enum ItemKind : uint8_t { GOLD = 1, CONSUMABLE = 2, WEAPON = 3, ARMOR = 4 };	// (GOLD: an amount, goldAmount(index), in no table here)
	constexpr int CONSUMABLES = 32, WEAPONS = 59, ARMORS = 25, ACCESSORIES = 20;	// (accessories follow the armor in its table)

	// a room list's kinds (Entity::kind) and the objects that shut or open a way (Entity::id of kind OBJECT)
	enum : uint8_t { ENT_ENEMY = 1, ENT_OBJECT = 2, ENT_ITEM = 4, ENT_HARD_ITEM = 5, ENT_ALL_SOULS_ITEM = 6 };
	enum : uint8_t { OBJ_BOSS_DOOR = 2, OBJ_ONE_WAY_BOSS_DOOR = 4, OBJ_BARRIER_DOOR = 6, OBJ_BREAKABLE_BLOCK = 8,
		OBJ_CRUMBLING_WALL = 9, OBJ_BOSS_SPAWNER = 10, OBJ_FLAG_SPAWNER = 11, OBJ_TRIGGER_ZONE = 12, OBJ_WRECKING_BALL = 19,
		OBJ_REALM_PORTAL = 21, OBJ_REALM_VORTEX = 22, OBJ_ELEVATOR = 23, OBJ_INPUT_CHALLENGE = 34, OBJ_FLOOR_SWITCH_GATE = 53 };

	struct Exit
	{
		int room = -1;				// Rom::rooms' index
		int8_t cellX = 0, cellY = 0;	// the screen it is left by, from the room's first (outside it: -1, or its width)
		int16_t offsetX = 0;
		uint16_t cameraX = 0, cameraY = 0;	// where the next room is entered
	};
	struct Entity { int16_t x = 0, y = 0; uint8_t kind = 0, id = 0, flags = 0; uint16_t p0 = 0, p1 = 0; };
	struct Room
	{
		uint8_t area = 0, number = 0;
		uint8_t mapX = 0, mapY = 0;		// its first cell on the castle map
		uint8_t w = 1, h = 1;			// in screens of 256 px
		bool solid = false;				// it has a collision map
		std::vector<Exit> exits;
		std::vector<Entity> entities;
		uint32_t layer = 0;				// (the collision map's record)
	};
	enum class Edge : uint8_t { OPEN, BREAKABLE, DOOR, WALL };
	struct Cell { int16_t room = -1; bool save = false, warp = false; Edge top = Edge::OPEN, left = Edge::OPEN; };
	struct WallEdge { int8_t x = -1, y = -1; bool left = false; };	// the map edge of a breakable wall: a cell's top or left

	enum class When : uint8_t { ALWAYS, HARD, ALL_SOULS };	// an item only in hard mode, or only once every soul is owned
	struct Placed
	{
		int flag = 0;				// its bit in the picked-up flags
		When when = When::ALWAYS;
		bool isSoul = false;
		uint8_t kind = 0;			// ItemKind, or SoulKind
		uint8_t index = 0;			// in its table, or the soul's number, from 0
		int room = -1;
		int16_t x = 0, y = 0;		// in the room, px
		uint8_t cellX = 0, cellY = 0;	// on the map
	};
	struct Item { std::string name, text; int attack = 0, defense = 0; std::array<int8_t, 4> stats{}; };	// STR CON INT LCK
	struct Enemy
	{
		std::string name;
		uint32_t create = 0, update = 0;	// (its functions: what a live slot of the game's memory points to)
		int hp = 0, exp = 0, attack = 0, defense = 0;
		int drop[2] = { -1, -1 };	// items by their number among all (itemName), -1 none
		uint8_t dropRate[2] = { 0, 0 };
		uint8_t soulRate = 0;
		int soul = -1;				// Rom::souls' index
		uint16_t weak = 0, resist = 0;	// ATTR_*
		std::vector<int> rooms;		// where the room lists put it
	};
	enum : uint16_t { ATTR_SLASH = 1, ATTR_FIRE = 2, ATTR_WATER = 4, ATTR_THUNDER = 8, ATTR_DARK = 0x10, ATTR_HOLY = 0x20,
		ATTR_POISON = 0x40, ATTR_CURSE = 0x80, ATTR_PETRIFY = 0x100 };
	struct Soul
	{
		SoulKind kind = BULLET;
		uint8_t number = 0;			// within its kind, from 0
		std::string name, text;
		int mp = 0;					// a bullet soul's for each use, a guardian's a second; 0 for the others
		std::vector<int> enemies;	// who leaves it
		int placed = -1;			// or Rom::placed's index, for one that lies in the castle
	};

	// a room's collision map, one byte for each 8x8 px tile (the game's own bits)
	struct Collision
	{
		int w = 0, h = 0;			// in tiles
		std::vector<uint8_t> tiles;
		uint8_t at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? 0xFF : tiles[(size_t)y * w + x]; }
	};
	enum : uint8_t { TILE_FLOOR = 1, TILE_SOLID = 2, TILE_FLIP = 4, TILE_WATER = 8, TILE_BASE = 0x30, TILE_SLOPE = 0xC0, TILE_BLOCK = 0xFF };

	class Rom
	{
	public:
		// the tables of a ROM; null with why when one can't be read
		static std::shared_ptr<const Rom> load(std::shared_ptr<const std::vector<uint8_t>> bytes, std::string* why);

		std::vector<Room> rooms;
		std::vector<Cell> cells;			// MAP_W x MAP_H
		std::array<WallEdge, WALLS> walls;
		std::vector<Placed> placed;			// in the order of the rooms
		std::vector<Enemy> enemies;
		std::vector<Soul> souls;			// bullet, guardian, enchanted, ability
		std::vector<Item> items[3];			// consumables, weapons, armor and accessories: item(kind, index)

		const Cell& cell(int x, int y) const { return cells[(size_t)(y * MAP_W + x)]; }
		int room(int area, int number) const;		// rooms' index, -1 none
		static int soulIndex(SoulKind k, int number);	// souls' index of a kind's number from 0, -1 out of range
		const Item* item(uint8_t kind, int index) const;	// null out of range
		const Item* itemByNumber(int number) const;	// by the number among all items, as an enemy's drops have it
		static ItemKind kindByNumber(int number);
		// a room's collision map, unpacked each time it is asked for: the caller keeps it while it needs it
		Collision collision(int room) const;

	private:
		std::shared_ptr<const std::vector<uint8_t>> data;
	};

	int goldAmount(int index);			// what a GOLD item's index is worth, 0 out of range
	const char* areaName(int area);		// "Castle Corridor", ... "" out of range
}
