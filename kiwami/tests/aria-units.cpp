// The Castlevania: Aria of Sorrow companion's code that needs no screen (ui/src/kiwami/aria/), checked on its own: the
// ROM's tables on a made-up ROM (aria/madeup.h), plain, in a .zip and in a .7z, and damaged in every way that matters;
// the memory reader and what it makes of the game's memory, on a made-up one with two saves' progress in it
// (aria/progress-*.txt); the odds, and what may be named; and what can be got now, following made-up rules. With ARIA_ROM=<the USA release> the real ROM's tables too,
// and Now's lists for a new game and the two saves (aria/now-*.txt; ARIA_NOW_OUT=<folder> writes what they are now).
// Built and run by kiwami/tests/units.sh with the host's g++ (the vendored C first, make -C ui kiwami-c, for the 7z
// reader), once more with -fsanitize=address,undefined:
//   g++ -std=c++17 -Wall -Werror -I ui/src kiwami/tests/aria-units.cpp <the sources units.sh lists> -lz -lpthread
//   ./aria-units kiwami/tests/aria
#include "aria/madeup.h"
#include "aria/ram.h"
#include "kiwami/aria/rom.h"
#include "kiwami/aria/romfile.h"
#include "kiwami/aria/rules.h"
#include "kiwami/aria/spoilers.h"
#include "kiwami/aria/state.h"
#include "nds/nitro.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <unistd.h>
#include <vector>

using namespace banana;
using namespace banana::kiwami::aria;

static int checks = 0, failed = 0;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "aria-units: FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define EQ(a, b) do { checks++; const std::string a_ = (a), b_ = (b); if (a_ != b_) { failed++; fprintf(stderr, "aria-units: FAIL %s:%d: %s is \"%s\", not \"%s\"\n", __FILE__, __LINE__, #a, a_.c_str(), b_.c_str()); } } while (0)
#define IS(a, b) do { checks++; const long long a_ = (long long)(a), b_ = (long long)(b); if (a_ != b_) { failed++; fprintf(stderr, "aria-units: FAIL %s:%d: %s is %lld, not %lld\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)

static std::string testDir;

static std::shared_ptr<const Rom> load(const std::vector<uint8_t>& b, std::string* why = nullptr)
{
	std::string w;
	auto r = Rom::load(std::make_shared<const std::vector<uint8_t>>(b), &w);
	if (why) *why = w;
	return r;
}

static void testTables()
{
	madeup::MadeUp m;
	m.map(madeup::four());
	std::string why;
	auto r = load(m.rom, &why);
	EQ(why, "");
	if (!r) { CHECK(r); return; }
	IS(r->rooms.size(), 4);
	IS(r->room(0, 2), 2); IS(r->room(1, 0), 3); IS(r->room(1, 1), -1);
	const Room& start = r->rooms[0];
	IS(start.mapX, 2); IS(start.mapY, 20); IS(start.w, 2); IS(start.h, 1); CHECK(start.solid);
	IS(start.exits.size(), 2);
	IS(start.exits[0].room, 1); IS(start.exits[0].cellY, -1);
	IS(start.exits[1].room, 2); IS(start.exits[1].cellX, 2);
	// the map: each room's cells, what is a save or a warp room, a wall and a door
	IS(std::count_if(r->cells.begin(), r->cells.end(), [](const Cell& c) { return c.room >= 0; }), 6);
	IS(r->cell(3, 20).room, 0); CHECK(r->cell(3, 20).save); CHECK(!r->cell(3, 20).warp);
	CHECK(r->cell(4, 20).warp); IS(r->cell(0, 0).room, -1);
	CHECK(r->cell(2, 20).left == Edge::WALL); CHECK(r->cell(3, 20).left == Edge::OPEN); CHECK(r->cell(4, 20).left == Edge::DOOR);
	CHECK(r->cell(2, 20).top == Edge::DOOR); CHECK(r->cell(3, 20).top == Edge::WALL);
	IS(r->walls[12].x, 12); IS(r->walls[12].y, 32); CHECK(r->walls[12].left);
	// the items that lie in the rooms
	IS(r->placed.size(), 5);
	const Placed& p = r->placed[0];
	IS(p.flag, 20); IS(p.kind, WEAPON); IS(p.index, 5); IS(p.cellX, 3); IS(p.cellY, 20); CHECK(p.when == When::ALWAYS); CHECK(!p.isSoul);
	CHECK(r->placed[1].isSoul); IS(r->placed[1].kind, ABILITY); IS(r->placed[1].index, 0); IS(r->placed[1].cellY, 19);
	CHECK(r->placed[2].when == When::HARD); IS(r->placed[3].kind, GOLD); IS(goldAmount(r->placed[3].index), 500);
	CHECK(r->placed[4].when == When::ALL_SOULS);
	// the tables
	IS(r->items[0].size(), 32); IS(r->items[1].size(), 59); IS(r->items[2].size(), 45);
	EQ(r->item(WEAPON, 5)->name, "Weapon 5"); IS(r->item(WEAPON, 5)->attack, 15); IS(r->item(WEAPON, 5)->stats[0], -2);
	EQ(r->item(WEAPON, 5)->text, "About Weapon 5. Its second line.");
	EQ(r->itemByNumber(91)->name, "Armor 0"); CHECK(!r->itemByNumber(136)); CHECK(!r->item(CONSUMABLE, 32)); CHECK(!r->item(GOLD, 1)); CHECK(!r->item(9, 0));
	IS(r->souls.size(), 120);
	const Soul& ability = r->souls[(size_t)Rom::soulIndex(ABILITY, 0)];
	EQ(ability.name, "Ability 0"); EQ(ability.text, "What Ability 0 does, by pressing Down + Jump."); IS(ability.placed, 1); CHECK(ability.enemies.empty());
	IS(r->souls[3].mp, 8); IS(r->souls[55 + 4].mp, 6); IS(r->souls[55 + 24].mp, 0);
	IS(Rom::soulIndex(BULLET, 55), -1); IS(Rom::soulIndex(ENCHANTED, 0), 79); IS(Rom::soulIndex(ABILITY, 6), -1);
	IS(r->enemies.size(), 113);
	const Enemy& e = r->enemies[21];		// (put there by a spawner that waits for a boss)
	EQ(e.name, "Enemy 21"); IS(e.hp, 121); IS(e.exp, 31); IS(e.soul, 21); IS(e.drop[0], 21); IS(e.drop[1], -1); IS(e.weak, 1 << 3);
	IS(e.update, 0x08002001 + 16 * 21); IS(e.rooms.size(), 1); IS(e.rooms.empty() ? -1 : e.rooms[0], 1);
	IS(r->enemies[112].soul, -1); IS(r->enemies[7].rooms.size(), 1); CHECK(r->enemies[8].rooms.empty());
	IS(r->souls[21].enemies.size(), 1);
	EQ(areaName(11), "Chaotic Realm"); EQ(areaName(12), ""); EQ(areaName(-1), "");
	// the collision maps, plain and packed the same
	const Collision c = r->collision(0);
	IS(c.w, 64); IS(c.h, 32); IS(c.at(0, 10), 0xFF); IS(c.at(1, 10), 0); IS(c.at(5, 25), 0xFF); IS(c.at(-1, 0), 0xFF); IS(c.at(64, 0), 0xFF);
	const Collision k = r->collision(2);
	const auto tile = madeup::four()[2].tile;
	bool same = k.w == 32 && k.h == 32;
	for (int y = 0; same && y < 32; y++) for (int x = 0; same && x < 32; x++) same = k.at(x, y) == tile(x, y);
	CHECK(same);
	IS(r->collision(4).w, 0); IS(r->collision(-1).w, 0);
	// a mirrored block: its tiles from the other side, a slope's own bits turned with it
	{
		madeup::MadeUp f = m;
		const uint32_t layer = f.layerAt[2];
		auto u32 = [&](uint32_t a) { a -= 0x08000000; return (uint32_t)(f.rom[a] | f.rom[a + 1] << 8 | f.rom[a + 2] << 16 | f.rom[a + 3] << 24); };
		f.w16(u32(layer + 12) + 2 * (6 * 8 + 2), 0x4000 | (6 * 8 + 2 + 1));
		auto rf = load(f.rom);
		const Collision cf = rf->collision(2);
		IS(cf.at(8, 24), tile(11, 24) ^ TILE_FLIP); IS(cf.at(11, 24), tile(8, 24) ^ TILE_FLIP); IS(cf.at(8, 25), 0xFF); IS(cf.at(12, 24), tile(12, 24));
	}
}

// a ROM cut short or with one of its pointers or numbers wrong: a reason, or what is left of it, and never a crash
static void testDamaged()
{
	madeup::MadeUp m;
	m.map(madeup::four());
	std::string why;
	CHECK(!load({}, &why)); EQ(why, "no ROM");
	for (size_t n : { (size_t)0x100, (size_t)0x1992, (size_t)0xE9644, (size_t)0x116700, (size_t)0x505B40, (size_t)0x506B40, (size_t)0x530010, m.rom.size() - 0x40 })
	{
		std::vector<uint8_t> cut(m.rom.begin(), m.rom.begin() + (long)n);
		why.clear();
		auto r = load(cut, &why);
		CHECK(!r || n == m.rom.size() - 0x40);
		if (!r) CHECK(!why.empty());
		else for (int i = 0; i < (int)r->rooms.size(); i++) r->collision(i);
	}
	struct Bad { const char* what; uint32_t at; uint32_t value; int size; bool refused; };
	const uint32_t room = m.roomAt[0], layer = m.layerAt[2];
	auto u32 = [&](uint32_t a) { a -= 0x08000000; return (uint32_t)(m.rom[a] | m.rom[a + 1] << 8 | m.rom[a + 2] << 16 | m.rom[a + 3] << 24); };
	const uint32_t ents = u32(room + 20), exits = u32(room + 24);
	const Bad bad[] = {
		{ "the areas' list", 0x08001990, 0x09FFFFF0, 4, true }, { "an area's list", u32(0x08001990), 0x20000000, 4, true },
		{ "the layers", room + 8, 0x0FFFFFFF, 4, false },		// (a room without walls)
		{ "the room's list", room + 20, 0x0FFFFFFF, 4, true }, { "the exits", room + 24, 0x03000000, 4, true },
		{ "an exit's room", exits, 0x08530002, 4, true }, { "the number of exits", room + 28, 0xFFFF, 2, true },
		{ "a room of no height", layer + 1, 0, 1, true }, { "the collision map", layer + 8, 0x09999999, 4, false },
		{ "the blocks", layer + 12, 0x09999999, 4, false }, { "a packed map that isn't", u32(layer + 8), 0x55, 1, false },
		{ "a packed map too large", u32(layer + 8) + 1, 0xFFFFFF, 3, false }, { "a reference before the start", u32(layer + 8) + 4, 0xFF, 1, false },
		{ "an item's soul", ents + 6, 9, 1, true }, { "an item's table", ents + 6, 0, 1, true }, { "an item's number", ents + 10, 200, 2, true },
		{ "an item's flag", ents + 8, 192, 2, true }, { "an enemy", ents + 12 + 6, 113, 1, true },
		{ "a soul left", 0x080E9644 + 24, 56, 1, true }, { "a soul's kind", 0x080E9644 + 23, 9, 1, true }, { "an item left", 0x080E9644 + 8, 300, 2, true },
		{ "an item out of order", 0x08505D3C, 7, 2, true }, { "a cell's room", 0x08116650, 0x0305, 2, true }, { "a wall", 0x081183B0, 99, 1, true },
		{ "a text", 0x08506B38 + 4 * 0x25D, 0xFFFFFFFF, 4, true },
	};
	for (const Bad& b : bad)
	{
		madeup::MadeUp d = m;
		for (int i = 0; i < b.size; i++) d.w8(b.at + (uint32_t)i, b.value >> (8 * i));
		why.clear();
		auto r = load(d.rom, &why);
		checks++;
		if (b.refused ? (bool)r || why.empty() : !r) { failed++; fprintf(stderr, "aria-units: FAIL damaged: %s: %s\n", b.what, r ? "taken" : why.empty() ? "no reason" : why.c_str()); }
		if (!r) continue;
		const Collision c = r->collision(2);
		checks++;
		if (c.w && c.tiles.size() != (size_t)c.w * c.h) { failed++; fprintf(stderr, "aria-units: FAIL damaged: %s: half a collision map\n", b.what); }
	}
	// a room's list with no end
	madeup::MadeUp d = m;
	for (uint32_t a = ents; a < 0x08000000 + d.rom.size(); a++) d.w8(a, 0);
	why.clear();
	CHECK(!load(d.rom, &why)); CHECK(!why.empty());
}

static bool have(const char* tool) { return system((std::string("command -v ") + tool + " >/dev/null 2>&1").c_str()) == 0; }

static void testFile()
{
	char dir[] = "/tmp/aria-units.XXXXXX";
	if (!mkdtemp(dir)) { CHECK(!"a temporary folder"); return; }
	const std::string t = dir;
	madeup::MadeUp m;
	m.map(madeup::four());
	{ std::ofstream f(t + "/Made Up.gba", std::ios::binary); f.write((const char*)m.rom.data(), (long)m.rom.size()); }
	{ std::ofstream f(t + "/readme.txt"); f << "not the game\n"; }
	CHECK(readRom(t + "/Made Up.gba") == m.rom);
	IS(readHeader(t + "/Made Up.gba").size(), 0xC0);
	CHECK(isAria(readHeader(t + "/Made Up.gba")));
	CHECK(readRom(t + "/none.gba").empty()); CHECK(readRom(t).empty()); CHECK(readRom(t + "/readme.txt").size() == 13);
	CHECK(!isAria(readHeader(t + "/readme.txt")));
	const std::string cd = "cd '" + t + "' && ";
	CHECK(!system((cd + "python3 -m zipfile -c rom.zip readme.txt 'Made Up.gba' && python3 -m zipfile -c empty.zip readme.txt && head -c 2000 rom.zip > cut.zip").c_str()));
	CHECK(readRom(t + "/rom.zip") == m.rom); CHECK(isAria(readHeader(t + "/rom.zip")));
	CHECK(readRom(t + "/empty.zip").empty()); CHECK(readRom(t + "/cut.zip").empty());
	const char* z7 = have("7zz") ? "7zz" : have("7z") ? "7z" : have("7za") ? "7za" : nullptr;
	if (z7)
	{
		CHECK(!system((cd + z7 + " a -bd rom.7z readme.txt 'Made Up.gba' >/dev/null && head -c 2000 rom.7z > cut.7z").c_str()));
		CHECK(readRom(t + "/rom.7z") == m.rom); CHECK(isAria(readHeader(t + "/rom.7z"))); CHECK(readRom(t + "/cut.7z").empty());
	}
	else printf("aria-units: the .7z skipped, no 7zz\n");
	// which release it is
	std::string sha1;
	CHECK(!isUsa(m.rom, &sha1)); IS(sha1.size(), 40);
	setenv("KIWAMI_ARIA_SHA1", sha1.c_str(), 1);
	CHECK(isUsa(m.rom, nullptr)); m.rom[0x200] ^= 1; CHECK(!isUsa(m.rom, nullptr));
	unsetenv("KIWAMI_ARIA_SHA1");
	CHECK(!isUsa({}, nullptr));
	CHECK(!system(("rm -rf '" + t + "'").c_str()));
}

// the reader: what it asks for and when, and which replies it takes
static void testReader()
{
	madeup::Ram ram;
	Reader r;
	EQ(r.requests(0), "");		// (not opened)
	r.open();
	const std::string first = r.requests(1000);
	IS(std::count(first.begin(), first.end(), '\n'), 7);
	CHECK(first.find("READ_CORE_MEMORY 200009c 740\n") != std::string::npos);
	EQ(r.requests(1300), "");	// not the next before an answer
	EQ(r.requests(10900), "");
	EQ(r.requests(11000), first);	// (10 s without one: asked again)
	const std::string all = ram.answer(first);
	// another companion's replies, an address of its own with another length, RetroArch's other lines
	r.feed("READ_CORE_MEMORY 2024284 01 02 03\nREAD_CORE_MEMORY 200009c 01 02\n[INFO] something\n", 82);
	IS(r.serial(), 0);
	for (size_t i = 0; i < all.size(); i += 777) { IS(r.serial(), 0); r.feed(all.data() + i, std::min<size_t>(777, all.size() - i)); }
	IS(r.serial(), 1);
	r.feed(all.data(), all.size());	// (the late answer to the first asking: nothing waits for it)
	IS(r.serial(), 1);
	EQ(r.error(), "");
	EQ(r.requests(11200), "");
	EQ(r.requests(11250), first);
	// the slots, every other set, and kept in between
	std::string a = ram.answer(first);
	r.feed(a.data(), a.size());
	CHECK(!r.memory().slots);
	r.want(true);
	const std::string more = r.requests(11500);
	IS(std::count(more.begin(), more.end(), '\n'), 7 + 47);
	CHECK(more.find("READ_CORE_MEMORY 2001260 4\n") != std::string::npos);
	CHECK(more.find("READ_CORE_MEMORY 20012d0 72\n") != std::string::npos);
	a = ram.answer(more);
	r.feed(a.data(), a.size());
	CHECK(r.memory().slots);
	EQ(r.requests(11750), first);
	a = ram.answer(first);
	r.feed(a.data(), a.size());
	CHECK(r.memory().slots); CHECK(r.memory().at(0x020012D0, 72)); CHECK(!r.memory().at(0x020012D0, 73)); CHECK(r.memory().at(0x02001260, 4));
	EQ(r.requests(12000), more);
	r.want(false);
	a = ram.answer(more);
	r.feed(a.data(), a.size());
	EQ(r.requests(12250), first);
	a = ram.answer(first);
	r.feed(a.data(), a.size());
	CHECK(!r.memory().slots); CHECK(!r.memory().at(0x020012D0, 1));
	// a read the emulator refuses: the reason, and no memory of before
	CHECK(r.memory().at(0x02000010, 4));
	r.requests(12500);
	a = ram.answer(first);
	a.replace(0, a.find('\n'), "READ_CORE_MEMORY 2000010 -1 no memory map defined");
	r.feed(a.data(), a.size());
	EQ(r.error(), "no data: READ_CORE_MEMORY 2000010 -1 no memory map defined");
	CHECK(!r.memory().at(0x02000010, 4)); CHECK(!r.memory().at(0x0200009C, 1));
	madeup::MadeUp m;
	m.map(madeup::four());
	auto rom = load(m.rom);
	CHECK(rom && parse(r.memory(), *rom).mode == Mode::WAITING);
	// a line with no end doesn't grow for ever, and the next set still comes
	r.requests(12750);
	const std::string junk(70000, 'x');
	r.feed(junk.data(), junk.size());
	r.feed("\n", 1);
	a = ram.answer(first);
	r.feed(a.data(), a.size());
	EQ(r.error(), "");
	r.close();
	EQ(r.requests(99999), ""); IS(r.serial(), 0);
}

static State stateOf(const madeup::Ram& ram, const Rom& rom, bool slots = false)
{
	Reader r;
	r.open();
	r.want(slots);
	const std::string a = ram.answer(r.requests(0));
	r.feed(a.data(), a.size());
	IS(r.serial(), 1);
	return parse(r.memory(), rom);
}

static void testState()
{
	madeup::MadeUp m;
	m.map(madeup::four());
	auto rom = load(m.rom);
	if (!rom) { CHECK(rom); return; }
	madeup::Ram ram;
	CHECK(stateOf(ram, *rom).mode == Mode::WAITING);	// (all zero: before the title screen)
	ram.playing(0, 0);
	State s = stateOf(ram, *rom);
	CHECK(s.mode == Mode::CASTLE); IS(s.room, 0); CHECK(!s.hard); CHECK(!s.bossFight); IS(s.cells(), 0); IS(s.soulsOwned(), 0);
	IS(s.weapon, -1); IS(s.armor, -1); IS(s.accessory, -1); IS(s.equipped[0], -1); IS(s.cellX, 2); IS(s.cellY, 20);
	IS(expForLevel(1), 0); IS(expForLevel(2), 84); IS(expForLevel(99), 99 * 100 * 305);
	// every field
	ram.w8(0xA1, 0x10);
	ram.w32(0x42C, 0x103);
	ram.w32(0x1320C, 100 << 16); ram.w32(0xA098, 200 << 16 | 0x8000);	// (300 px in: the second screen)
	ram.w8(0x13279, 34); ram.w16(0x1327A, 210); ram.w16(0x1327C, 90); ram.w16(0x1327E, 480); ram.w16(0x13280, 200);
	ram.w16(0x131EE, 77); ram.w16(0x131F0, 41);
	for (uint32_t i = 0; i < 4; i++) ram.w16(0x131F2 + 2 * i, 20 + i);
	ram.w16(0x131F2, 0xFFFE);		// (a curse's strength may be under 0)
	ram.w32(0x1328C, 123456); ram.w32(0x13290, 65000); ram.w16(0x13270, 2);
	ram.w8(0x13268, 5); ram.w8(0x13269, 3); ram.w8(0x1326A, 24); ram.w8(0x1326B, 35); ram.w8(0x1326C, 2); ram.w8(0x1326D, 40);
	ram.w8(0x13294 + 31, 9); ram.w8(0x132B4 + 58, 1); ram.w8(0x132EF + 24, 2); ram.w8(0x13308, 3);
	ram.w8(0x1331C + 1, 0x20); ram.w8(0x1331C + 28 + 1, 0x10);		// (the fourth bullet soul: 2 in one group, 1 in the other)
	ram.w8(0x13354 + 11, 0x40); ram.w8(0x1336E + 17, 0x05); ram.w8(0x13396, 0x21);
	ram.w8(0x133A0 + 14, 1); ram.w8(0x133B0 + 1, 2); ram.w8(0x133C0 + 1, 4);
	ram.w8(0x33C + 0x7B / 8, 1 << (0x7B & 7)); ram.w8(0x33C + 31, 0x80); ram.w8(0x360 + 2, 0x10); ram.w8(0x360 + 23, 0x80);
	ram.w8(0x378, 0x81); ram.w16(0x37E, 0x8001);
	ram.w32(0xB4 + 8 * 20 + 4, 0x0C); ram.w32(0xB4 + 8 * 20, 0xF0); ram.w32(0xB4 + 8 * 79 + 4, 0x80000000);
	s = stateOf(ram, *rom);
	CHECK(s.hard); CHECK(s.bossFight); IS(s.cellX, 3); IS(s.cellY, 20); IS(s.x, 300); IS(s.y, 0);
	IS(s.level, 34); IS(s.hp, 210); IS(s.mp, 90); IS(s.maxHp, 480); IS(s.maxMp, 200); IS(s.attack, 77); IS(s.defense, 41);
	IS(s.stats[0], -2); IS(s.stats[3], 23); IS(s.exp, 123456); IS(s.gold, 65000); IS(s.status, 2);
	IS(s.weapon, 5); IS(s.armor, 2); IS(s.accessory, SOUL_EATER_RING);
	IS(s.equipped[0], 2); IS(s.equipped[1], 55 + 23); IS(s.equipped[2], 79 + 34);
	IS(s.items[31], 9); IS(s.weapons[58], 1); IS(s.armors[24], 2); IS(s.armors[25], 3);
	IS(s.souls[3], 3); IS(s.souls[55 + 23], 4); IS(s.souls[79 + 34], 5); CHECK(s.owns(ABILITY, 0)); CHECK(s.owns(ABILITY, 5)); CHECK(!s.owns(ABILITY, 1));
	IS(s.soulsOwned(), 5);
	CHECK(s.defeated[112]); IS(s.defeated.count(), 1); CHECK(s.dropped[0][9]); CHECK(s.dropped[1][10]); IS(s.dropped[0].count() + s.dropped[1].count(), 2);
	CHECK(s.flags[0x7B]); CHECK(s.flags[255]); IS(s.flags.count(), 2); CHECK(s.taken[20]); CHECK(s.taken[191]); IS(s.taken.count(), 2);
	IS(s.warps, 0x81); IS(s.bosses, 0x8001);
	CHECK(s.seen(2, 20)); CHECK(s.seen(3, 20)); CHECK(!s.seen(4, 20)); CHECK(s.seen(63, 39)); CHECK(!s.seen(63, 40)); CHECK(!s.seen(-1, 0)); IS(s.cells(), 3);
	IS(s.completion(), 3);
	CHECK(s.there(rom->placed[2])); CHECK(!s.there(rom->placed[4]));
	IS(s.frames, 0);
	// the same memory, the same state; the time played changes nothing, a hit does
	ram.w32(0xAC, 5000);
	CHECK(stateOf(ram, *rom) == s);
	ram.w16(0x1327A, 0xFFFB);
	const State hit = stateOf(ram, *rom);
	CHECK(hit != s); IS(hit.hp, 0);
	// the player beyond the room's edge, as in a door, stays on its cells
	ram.w32(0x1320C, (uint32_t)-(40 << 16)); ram.w32(0xA098, 0);
	IS(stateOf(ram, *rom).cellX, 2);
	ram.w32(0x1320C, 250 << 16); ram.w32(0xA098, 300 << 16);
	IS(stateOf(ram, *rom).cellX, 3);
	// the modes
	ram.w8(0x9F, 63); CHECK(stateOf(ram, *rom).mode == Mode::WAITING);	// no such room
	ram.w8(0x9F, 0);
	ram.w8(0x13266, 1); CHECK(stateOf(ram, *rom).mode == Mode::JULIUS);
	ram.w8(0x4CC, 1); ram.w8(0x9E, 77); ram.w32(0xB0, 9000);
	// (Boss Rush's clock is in a slot of its own, read with the enemies': not the time played, 5000 here)
	ram.w32(0x1260, 11313);
	s = stateOf(ram, *rom, true);
	CHECK(s.mode == Mode::BOSS_RUSH); IS(s.room, -1); IS(s.frames, 11313); IS(s.bestFrames, 9000);
	IS(stateOf(ram, *rom).frames, 0);
	ram.w32(0x1260, 0x34BBE); IS(stateOf(ram, *rom, true).frames, 216000 - 2);	// (where the game stops it)
	ram.w32(0x1260, 0x08001234); IS(stateOf(ram, *rom, true).frames, 0);		// (something else in the slot, before the first fight)
	ram.w8(0x10, 1); CHECK(stateOf(ram, *rom) == State());		// (the title screen: nothing of before)
	std::vector<madeup::Room> rooms = madeup::four();
	rooms[3].area = REALM;
	madeup::MadeUp m2;
	m2.map(rooms);
	auto realm = load(m2.rom);
	ram.clear();
	ram.playing(REALM, 0);
	CHECK(realm && stateOf(ram, *realm).mode == Mode::REALM);

	// the enemies in the room: a slot counts with that enemy's own function, not its shots', nor one of another kind
	ram.clear();
	ram.playing(0, 1);
	auto slot = [&](int i, uint32_t update, int enemy, int hp) { const uint32_t a = 0x4E4 + 0x84 * (uint32_t)(0x1B + i); ram.w32(a, update); ram.w8(a + 0x36, (uint8_t)enemy); ram.w16(a + 0x34, (uint32_t)hp); };
	slot(0, 0x08002001 + 16 * 21, 21, 60000);
	slot(3, 0x08002001 + 16 * 21, 22, 10);
	slot(5, 0x08009999, 21, 0);
	slot(7, 0, 0, 5);
	slot(45, 0x08002001 + 16 * 7, 7, 107);
	slot(9, 0x08002001, 200, 1);
	CHECK(stateOf(ram, *rom).foes.empty());
	s = stateOf(ram, *rom, true);
	IS(s.foes.size(), 2);
	if (s.foes.size() == 2) { IS(s.foes[0].enemy, 21); IS(s.foes[0].hp, 60000); IS(s.foes[1].slot, 45); IS(s.foes[1].hp, 107); }
	// who a fight is with: the castle's boss, though another has more HP; of several slots of one, that with the most
	// left; without one of the castle's, the enemy with the most HP by its table
	CHECK(bossFoe(s, *rom) && bossFoe(s, *rom)->enemy == 21); CHECK(!bossFoe(State(), *rom));
	const auto fought = [&](int slot, int enemy, int hp) { s.foes.push_back({ slot, enemy, hp }); return *bossFoe(s, *rom); };
	IS(fought(50, 0x6C, 300).enemy, 0x6C); IS(fought(51, 0x6C, 900).slot, 51); IS(fought(52, 0x6C, 0xFFF0).slot, 51); IS(fought(53, 0x6D, 5000).slot, 53);
	IS(fought(54, 30, 9000).slot, 53);

	// the two saves, one after the other in the same memory: what the first had doesn't stay
	for (int i = 0; i < 3; i++)
	{
		const bool most = i != 1;
		ram.clear();
		ram.playing(0, 0);
		CHECK(ram.progress(testDir + (most ? "/progress-99.txt" : "/progress-49.txt")));
		s = stateOf(ram, *rom);
		IS(s.cells(), most ? 842 : 417); IS(s.completion(), most ? 992 : 491);
		IS(s.hard, !most); CHECK(s.owns(ABILITY, 3)); CHECK(!s.owns(ABILITY, 4)); IS(s.owns(ABILITY, 5), most);
		IS(s.bosses, most ? 0x9C77 : 0x9C10);
	}
	IS(bosses().size(), 11);
	int mask = 0;
	for (const Boss& b : bosses()) mask |= 1 << b.bit;
	IS(mask, 0x9CF7);
}

static void testOdds()
{
	Enemy merman;
	merman.soulRate = 7; merman.soul = 3;
	auto is = [&](const Odds& o, int hits, int range) { IS(o.hits, hits); IS(o.range, range); };
	// 7 * 8 + 32 - 19 / 16 = 87
	is(soulOdds(merman, 19, false, false, false), 6, 87);
	is(soulOdds(merman, 19, false, true, false), 14, 87);
	is(soulOdds(merman, 19, true, false, false), 3, 87);
	is(soulOdds(merman, 19, true, true, true), 11, 87);
	is(soulOdds(merman, 19, false, false, true), 7, 87);
	is(soulOdds(merman, 0, false, false, false), 6, 88);
	// the items: the first one three times in four, 4 in its rate * 4 + 16 less a sixteenth of Luck; the Rare Ring's part
	Enemy zombie;
	zombie.drop[0] = 92; zombie.drop[1] = 33; zombie.dropRate[0] = 20; zombie.dropRate[1] = 30;
	is(dropOdds(zombie, 0, 34, false), 24, 8 * 94); is(dropOdds(zombie, 1, 34, false), 8, 8 * 134);
	is(dropOdds(zombie, 0, 0, true), 40, 8 * 96); is(dropOdds(zombie, 1, 0, true), 24, 8 * 136);
	zombie.dropRate[0] = 1; is(dropOdds(zombie, 0, 999, false), 24, 8 * 16);
	zombie.drop[1] = -1; is(dropOdds(zombie, 1, 34, false), 0, 1);
	merman.soulRate = 1;
	is(soulOdds(merman, 999, false, false, false), 6, 16);		// 8 + 32 - 62: never under 16
	IS(kills({ 6, 87 }), 15); IS(kills({ 14, 87 }), 7); IS(kills({ 6, 16 }), 3);
	merman.soulRate = 0;
	is(soulOdds(merman, 19, false, false, false), 1, 1); IS(kills({ 1, 1 }), 1);
	merman.soul = -1;
	is(soulOdds(merman, 19, false, false, false), 0, 1); IS(kills({ 0, 1 }), 0);
}

static void testSpoilers()
{
	madeup::MadeUp m;
	m.map(madeup::four());
	auto rom = load(m.rom);
	if (!rom) { CHECK(rom); return; }
	State s;
	const Spoilers no = Spoilers::HIDDEN, all = Spoilers::ALL;
	EQ(itemLabel(rom->placed[0], s, *rom, no), "Weapon"); EQ(itemLabel(rom->placed[0], s, *rom, all), "Weapon 5");
	EQ(itemLabel(rom->placed[1], s, *rom, no), "Ability soul"); EQ(itemLabel(rom->placed[1], s, *rom, all), "Ability 0");
	EQ(itemLabel(rom->placed[2], s, *rom, no), "Accessory"); EQ(itemLabel(rom->placed[3], s, *rom, no), "Gold");
	EQ(itemLabel(rom->placed[3], s, *rom, all), "500 gold");
	s.taken[20] = true;
	EQ(itemLabel(rom->placed[0], s, *rom, no), "Weapon 5");
	EQ(enemyLabel(21, s, *rom, no), "???"); EQ(enemyLabel(21, s, *rom, all), "Enemy 21");
	EQ(soulLabel(21, s, *rom, no), "???"); EQ(soulLabel(21, s, *rom, all), "Bullet 21");
	s.defeated[21] = true;
	EQ(enemyLabel(21, s, *rom, no), "Enemy 21"); EQ(soulLabel(21, s, *rom, no), "Bullet 21");
	s.souls[22] = 1;		// (its soul from a trade)
	EQ(enemyLabel(22, s, *rom, no), "Enemy 22"); EQ(soulLabel(22, s, *rom, no), "Bullet 22");
	const Boss golem{ 12, 0x45 };
	EQ(bossLabel(golem, s, *rom, no), "???"); EQ(bossLabel(golem, s, *rom, all), "Enemy 69");
	s.foes = { { 0, 0x45, 10 } };
	EQ(bossLabel(golem, s, *rom, no), "Enemy 69");
	s.foes.clear();
	s.bosses = 1 << 12;
	// (beaten is met on every page, its soul's too: Julius' kills don't set the bestiary's flag)
	EQ(bossLabel(golem, s, *rom, no), "Enemy 69"); EQ(enemyLabel(0x45, s, *rom, no), "Enemy 69"); EQ(enemyLabel(0x36, s, *rom, no), "???");
	if (const int its = rom->enemies[0x45].soul; its >= 0) CHECK(soulLabel(its, s, *rom, no) != "???");
	const int placed = Rom::soulIndex(ABILITY, 0);
	EQ(soulLabel(placed, s, *rom, no), "???");
	s.souls[(size_t)placed] = 1;
	EQ(soulLabel(placed, s, *rom, no), "Ability 0");
	CHECK(!wallShown(4, s, no)); CHECK(wallShown(4, s, all));
	s.flags[4] = true;
	CHECK(wallShown(4, s, no)); CHECK(!endingShown(no)); CHECK(endingShown(all));
}

// what can be got now, by rules for the made-up castle: the start (0) with a tall room over it (1), then 2, then 3
static const char MADE_UP_SHA1[] = "00000000000000000000000000000000000000aa";
static std::shared_ptr<const Rules> rulesOf(const std::string& body, const Rom& rom, std::string* why = nullptr, const std::string& head = std::string("aria-rules 1\nrom ") + MADE_UP_SHA1 + "\nmade x y z\nfixes 0\n")
{
	char path[] = "/tmp/aria-rules.XXXXXX";
	close(mkstemp(path));
	std::ofstream(path) << "# made up\n" << head << body;
	std::string w;
	auto r = Rules::load(path, MADE_UP_SHA1, rom, &w);
	unlink(path);
	if (why) *why = w;
	return r;
}
static int placedOf(const Rom& rom, int flag)
{
	for (size_t i = 0; i < rom.placed.size(); i++) if (rom.placed[i].flag == flag) return (int)i;
	return -1;
}

static void testRules()
{
	madeup::MadeUp m;
	m.map(madeup::four());
	auto rom = load(m.rom);
	if (!rom) { CHECK(rom); return; }
	const int GOT = placedOf(*rom, 20), ABILITY_ITEM = placedOf(*rom, 1), HARD = placedOf(*rom, 40), COINS = placedOf(*rom, 41), LAST = placedOf(*rom, 42);
	auto soul = [](State& s, SoulKind k, int n) { s.souls[(size_t)Rom::soulIndex(k, n)] = 1; };
	auto has = [&](const Reach& r, int item) { return r.items[(size_t)item].reached; };
	State none;
	none.mode = Mode::CASTLE, none.room = 0;
	// the ways: 0 the start, 1 up from it, 2 to the right, 3 down again, 4 back to it, 5 on to the last room, 6 back
	const std::string back = "way 1 0 0 w1 w2 i20\nway 2 0 0 w1 w2 i20\n";
	{
		// one way only: from 2 to 3 but not back, which being there once doesn't change; a double jump up
		auto r = rulesOf("way -1 0 0 w1:02 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 w5 i40 i41\nway 1 0 0 w1:02 w2 i20\nway 2 0 0 w1:02 w2 i20\nway 2 1 3 i42\nway 3 0 2 w4\n", *rom);
		if (!r) { CHECK(r); return; }
		Reach a = r->reach(none);
		CHECK(has(a, GOT)); CHECK(has(a, COINS)); CHECK(has(a, LAST)); CHECK(!has(a, ABILITY_ITEM)); CHECK(!a.rooms[1]); CHECK(a.rooms[3]);
		State s = none;
		soul(s, ABILITY, 1);
		CHECK(!has(r->reach(s), ABILITY_ITEM));		// (the slide isn't the double jump)
		soul(s, ABILITY, 2);
		CHECK(has(r->reach(s), ABILITY_ITEM));
		// where the player went without it: both cells of the way seen, not one of them
		s = none;
		s.visited[19] = 1ull << 2;
		CHECK(!has(r->reach(s), ABILITY_ITEM));
		s.visited[20] = 1ull << 2;
		CHECK(has(r->reach(s), ABILITY_ITEM));
		// Now: what is there and not taken, the ability soul first
		Now n = now(r->reach(s), s, *rom);
		IS(n.items.size(), 3); IS(n.items[0].placed, ABILITY_ITEM); IS(n.items[1].placed, GOT); IS(n.items[2].placed, COINS);
		IS(n.itemsIn[0], 3); IS(n.itemsIn[1], 0);
		s.hard = true;
		IS(now(r->reach(s), s, *rom).items.size(), 4); IS(now(r->reach(s), s, *rom).items[2].placed, HARD);
		s.taken[1] = s.taken[20] = true;
		IS(now(r->reach(s), s, *rom).items.size(), 2);
		for (auto& c : s.souls) c = 1;
		IS(now(r->reach(s), s, *rom).items.size(), 3); IS(now(r->reach(s), s, *rom).itemsIn[1], 1);
	}
	{
		// two souls at once, and what to equip: the least of it, along the whole way
		auto r = rulesOf("way -1 0 0 w1:602a w2 i20:10\nway 0 0 1 i1\nway 0 1 2 w5:40 i41:03d0\nway 1 0 0\nway 2 0 0\nway 2 1 3 i42:10\nway 3 0 2\n", *rom);
		if (!r) { CHECK(r); return; }
		State s = none;
		CHECK(!has(r->reach(s), GOT));
		soul(s, ENCHANTED, 0);
		CHECK(has(r->reach(s), GOT)); CHECK(!has(r->reach(s), LAST));
		IS(equipOf(0x40), EQUIP_FLYING_ARMOR | EQUIP_UNDINE); IS(equipOf(0xD0), EQUIP_CHARGE | EQUIP_UNDINE); IS(equipOf(0x2A), EQUIP_SKULA); IS(equipOf(0x0F), 0);
		soul(s, GUARDIAN, 0);
		Reach a = r->reach(s);
		CHECK(has(a, GOT)); IS(a.items[(size_t)GOT].equip, EQUIP_UNDINE);
		IS(a.items[(size_t)LAST].equip, EQUIP_FLYING_ARMOR | EQUIP_UNDINE);
		CHECK(!has(a, COINS));
		soul(s, GUARDIAN, 19);						// Curly: one of the three that charge
		IS(r->reach(s).items[(size_t)COINS].equip, EQUIP_CHARGE | EQUIP_UNDINE);
		const auto e = equipSouls(EQUIP_CHARGE | EQUIP_UNDINE, s);
		IS(e.size(), 2); IS(e[0], Rom::soulIndex(GUARDIAN, 19)); IS(e[1], Rom::soulIndex(ENCHANTED, 0));
		soul(s, ABILITY, 1), soul(s, ABILITY, 2);		// (slide and double jump do too, with nothing to equip)
		IS(r->reach(s).items[(size_t)COINS].equip, 0);
		CHECK(!has(r->reach(s), ABILITY_ITEM));
		soul(s, GUARDIAN, 1);
		IS(r->reach(s).items[(size_t)ABILITY_ITEM].equip, EQUIP_GIANT_BAT);
	}
	{
		// a boss holds the room he is in, with all that is behind it
		auto r = rulesOf("gate 2 B 8\nway -1 0 0 w1 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 w5 i41\n" + back + "way 2 1 3 i42\nway 3 0 2 w4\n", *rom);
		if (!r) { CHECK(r); return; }
		State s = none;
		Reach a = r->reach(s);
		CHECK(!has(a, COINS)); CHECK(!has(a, LAST)); CHECK(a.rooms[2]); CHECK(a.held[2]); IS(a.bosses, 8);
		s.bosses = 8;
		a = r->reach(s);
		CHECK(has(a, COINS)); CHECK(has(a, LAST)); CHECK(!a.held[2]); IS(a.bosses, 0);
	}
	{
		// an ability lets through a room; a flag's switch that can be stood on opens what it shuts
		auto r = rulesOf("gate 1 A 5\ngate 2 F 112\nway -1 0 0 w1 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 +w5 +i41\n" + back + "way 2 1 3 i42\nway 3 0 2 k:02\n", *rom);
		if (!r) { CHECK(r); return; }
		State s = none;
		CHECK(!has(r->reach(s), ABILITY_ITEM)); CHECK(!has(r->reach(s), COINS)); CHECK(!has(r->reach(s), LAST));
		soul(s, ABILITY, 5);
		CHECK(has(r->reach(s), ABILITY_ITEM));
		s.flags[112] = true;
		CHECK(has(r->reach(s), COINS)); CHECK(has(r->reach(s), LAST));
		s.flags[112] = false;
		s.visited[20] = 3ull << 4;					// (been to the last room and back: the switch is on that side)
		CHECK(!has(r->reach(s), COINS));
		soul(s, ABILITY, 2);
		CHECK(has(r->reach(s), COINS));
		// getting to the switch takes Undine: so does what it opens, until it has been stood on
		r = rulesOf("gate 2 F 112\nway -1 0 0 w1 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 +i41\n" + back + "way 2 1 3 i42\nway 3 0 2 k:10\n", *rom);
		soul(s, ENCHANTED, 0);
		IS(r->reach(s).items[(size_t)COINS].equip, EQUIP_UNDINE); IS(r->reach(s).items[(size_t)GOT].equip, 0);
		s.flags[112] = true;
		IS(r->reach(s).items[(size_t)COINS].equip, 0);
	}
	{
		// a breakable wall can be gone through, and what is behind it says so until it is broken
		auto r = rulesOf("gate 2 W 7\nway -1 0 0 w1 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 +w5 i41\n" + back + "way 2 1 3 i42\nway 3 0 2 w4\n", *rom);
		if (!r) { CHECK(r); return; }
		State s = none;
		Reach a = r->reach(s);
		CHECK(has(a, LAST)); IS(a.items[(size_t)LAST].wall, 7); IS(a.items[(size_t)COINS].wall, -1);
		s.flags[7] = true;
		IS(r->reach(s).items[(size_t)LAST].wall, -1);
		// (either of two bosses opens the barrier's kind)
		r = rulesOf("gate 2 D 5\nway -1 0 0 w1 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 +w5 i41\n" + back + "way 2 1 3 i42\nway 3 0 2 w4\n", *rom);
		CHECK(!has(r->reach(none), LAST)); IS(r->reach(none).bosses, 0);
		for (int b : { 1, 4 }) { s = none; s.bosses = (uint16_t)b; CHECK(has(r->reach(s), LAST)); }
	}
	{
		// the souls of enemies where the player can go, the best odds first
		auto r = rulesOf("way -1 0 0 w1:02 w2 i20\nway 0 0 1 i1\nway 0 1 2\n", *rom);
		State s = none;
		Now n = now(r->reach(s), s, *rom);
		IS(n.souls.size(), 1); IS(n.souls[0].enemy, 7); IS(n.souls[0].room, 0); IS(n.soulsIn[0], 1);
		soul(s, ABILITY, 2);
		IS(now(r->reach(s), s, *rom).souls.size(), 1);	// (the other one comes once a boss is beaten)
		s.bosses = 1 << 8;
		n = now(r->reach(s), s, *rom);
		IS(n.souls.size(), 2);
		CHECK(n.souls[0].odds.hits * n.souls[1].odds.range >= n.souls[1].odds.hits * n.souls[0].odds.range);
		s.souls[(size_t)rom->enemies[7].soul] = 1;
		IS(now(r->reach(s), s, *rom).souls.size(), 1);
		// when the lists have to be made again
		State o = s;
		CHECK(!nowChanged(s, o));
		o.hp = 5, o.gold = 9, o.cellX = 7;
		CHECK(!nowChanged(s, o));
		o.stats[3] = 9;
		CHECK(nowChanged(s, o));
		o = s; o.visited[3] = 1; CHECK(nowChanged(s, o));
	}
	// files that can't be used
	const std::string whole = "way -1 0 0 w1 i20\nway 0 0 1 i1\n";
	std::string why;
	CHECK(rulesOf(whole, *rom, &why)); EQ(why, "");
	auto bad = [&](const std::string& body, const char* says, const std::string& head = std::string("aria-rules 1\nrom ") + MADE_UP_SHA1 + "\n")
	{
		CHECK(!rulesOf(body, *rom, &why, head));
		CHECK(why.find(says) != std::string::npos);
	};
	bad(whole, "another format", "aria-rules 2\n"); bad(whole, "isn't the companion's", ""); bad(whole, "another ROM", "aria-rules 1\nrom abc\n");
	bad(whole, "cut short", "aria-rules 1\n"); bad("", "cut short"); bad("way -1 0 0 w1 i20\n", "cut short"); bad("way -1 0 9\n", "not a way"); bad("way 7 0 0\n", "not a way");
	bad("way\n", "not a way"); bad("way -1 0 0 i77\n", "doesn't have"); bad("way -1 0 0 z\n", "not a target"); bad("way -1 0 0 +\n", "not a target");
	bad("way -1 0 0 w0:\n", "needs"); bad("way -1 0 0 w0:1\n", "needs"); bad("way -1 0 0 w0:zz\n", "needs"); bad("way -1 0 0 w0:f0\n", "needs");
	bad("gate 4 B 1\n", "not a gate"); bad("gate 0 Q 1\n", "not a gate"); bad("gate 0 W 13\n", "not a gate"); bad("gate 0 F 256\n", "not a gate");
	CHECK(!Rules::load("/nonexistent/rules.txt", MADE_UP_SHA1, *rom, &why)); EQ(why, "no /nonexistent/rules.txt");
}

// Now with the real rules, for a new game and the two saves: held against the committed lists
static void testRealNow(const Rom& rom)
{
	std::string why;
	auto rules = Rules::load(testDir + "/../../rootfs/usr/share/banana/companions/aria/rules.txt", "abd71fe01ebb201bcc133074db1dd8c5253776c7", rom, &why);
	EQ(why, "");
	if (!rules) { CHECK(rules); return; }
	double most = 0;
	for (const char* name : { "new", "49", "99" })
	{
		madeup::Ram ram;
		ram.playing(0, 0);
		if (name[0] != 'n') CHECK(ram.progress(testDir + "/progress-" + name + ".txt"));
		const State s = stateOf(ram, rom);
		double best = 1e9;
		Reach r;
		Now n;
		for (int i = 0; i < 20; i++)
		{
			const auto t = std::chrono::steady_clock::now();
			r = rules->reach(s), n = now(r, s, rom);
			best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
		}
		most = std::max(most, best);
		// numbers only: an item's flag, what to equip and the wall; a soul, its enemy and the odds; a boss's bit
		std::string text = "# aria now 1\n";
		for (const auto& i : n.items) text += "item " + std::to_string(rom.placed[(size_t)i.placed].flag) + " " + std::to_string(i.equip) + " " + std::to_string(i.wall) + "\n";
		for (const auto& h : n.souls) text += "soul " + std::to_string(h.soul) + " " + std::to_string(h.enemy) + " " + std::to_string(h.odds.hits) + "/" + std::to_string(h.odds.range) + "\n";
		for (const auto& b : n.bosses) text += "boss " + std::to_string(b.bit) + "\n";
		const std::string file = std::string("/now-") + name + ".txt";
		if (const char* out = getenv("ARIA_NOW_OUT")) std::ofstream(out + file) << text;
		std::ifstream in(testDir + file);
		CHECK(std::string(std::istreambuf_iterator<char>(in), {}) == text);

		// a soul more never takes anything away
		srand(47);
		for (int round = 0; round < 200; round++)
		{
			State a = s;
			for (int i = 55; i < SOULS; i++) a.souls[(size_t)i] = rand() & 1;
			State b = a;
			b.souls[(size_t)(55 + rand() % (SOULS - 55))] = 1;
			const Reach x = rules->reach(a), y = rules->reach(b);
			bool less = (x.bosses & ~y.bosses) != 0;
			for (size_t i = 0; i < x.items.size(); i++) less |= x.items[i].reached && !y.items[i].reached;
			for (size_t i = 0; i < x.rooms.size(); i++) less |= x.rooms[i] && !y.rooms[i];
			if (less) { CHECK(!less); break; }
		}
	}
#ifndef __SANITIZE_ADDRESS__
	CHECK(most < 1);
#endif
	printf("aria-units: Now worked out in %.2f ms\n", most);
}

// the real ROM's tables, when it is given: the counts the investigation found, by another reader
static void testRealRom(const char* path)
{
	auto bytes = std::make_shared<const std::vector<uint8_t>>(readRom(path));
	std::string why, sha1;
	CHECK(isUsa(*bytes, &sha1));
	auto r = Rom::load(bytes, &why);
	EQ(why, "");
	if (!r) { CHECK(r); return; }
	size_t exits = 0, solid = 0;
	for (const Room& m : r->rooms) { exits += m.exits.size(); solid += m.solid; }
	IS(r->rooms.size(), 343); IS(exits, 725); IS(solid, 342);	// (the last has no walls: a scene's)
	auto cells = [&](auto f) { return std::count_if(r->cells.begin(), r->cells.end(), f); };
	IS(cells([](const Cell& c) { return c.room >= 0; }), 932); IS(cells([](const Cell& c) { return c.save; }), 20); IS(cells([](const Cell& c) { return c.warp; }), 8);
	auto items = [&](When w) { return std::count_if(r->placed.begin(), r->placed.end(), [&](const Placed& p) { return p.when == w; }); };
	IS(items(When::ALWAYS), 115); IS(items(When::HARD), 5); IS(items(When::ALL_SOULS), 1);
	std::set<int> flags;
	for (const Placed& p : r->placed) { flags.insert(p.flag); IS(r->cell(p.cellX, p.cellY).room, p.room); }
	IS(flags.size(), 121);
	IS(r->enemies.size(), 113); IS(r->souls.size(), 120);
	int without = 0, dropped = 0, lying = 0;
	for (const Enemy& e : r->enemies) { without += e.soul < 0; CHECK(!e.name.empty()); CHECK(e.soul < 0 || !e.rooms.empty()); }
	for (const Soul& s : r->souls) { dropped += !s.enemies.empty(); lying += s.placed >= 0; CHECK(!s.name.empty()); CHECK(!s.text.empty()); CHECK(s.enemies.empty() == (s.placed >= 0)); }
	IS(without, 3); IS(dropped, 110); IS(lying, 10);
	for (const WallEdge& w : r->walls) { const Cell& c = r->cell(w.x, w.y); CHECK((w.left ? c.left : c.top) == Edge::BREAKABLE); }
	for (const Boss& b : bosses()) CHECK(!r->enemies[b.enemy].rooms.empty());
	EQ(r->enemies[bosses()[0].enemy].name, "Creaking Skull"); EQ(r->enemies[bosses()[10].enemy].name, "Chaos");
	EQ(r->item(ARMOR, SOUL_EATER_RING)->name, "Soul Eater Ring");
	for (int i = 0; i < 343; i++) CHECK(r->collision(i).tiles.empty() == !r->rooms[(size_t)i].solid);
	printf("aria-units: the USA release's tables checked\n");
	testRealNow(*r);
}

int main(int argc, char** argv)
{
	testDir = argc > 1 ? argv[1] : "kiwami/tests/aria";
	testTables();
	testDamaged();
	testFile();
	testReader();
	testState();
	testOdds();
	testSpoilers();
	testRules();
	const char* rom = getenv("ARIA_ROM");
	if (rom && *rom) testRealRom(rom);
	else printf("aria-units: the real ROM's tables skipped, no ARIA_ROM\n");
	printf("aria-units: %d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}
