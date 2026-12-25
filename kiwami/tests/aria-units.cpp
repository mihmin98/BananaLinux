// The Castlevania: Aria of Sorrow companion's code that needs no screen (ui/src/kiwami/aria/), checked on its own: the
// ROM's tables on a made-up ROM (aria/madeup.h), plain, in a .zip and in a .7z, and damaged in every way that matters.
// With ARIA_ROM=<the USA release> the real ROM's tables too.
// Built and run by kiwami/tests/ci.sh with the host's g++ (the vendored C first, make -C ui kiwami-c, for the 7z
// reader), once more with -fsanitize=address,undefined:
//   g++ -std=c++17 -Wall -Werror -I ui/src kiwami/tests/aria-units.cpp <the sources ci.sh lists> -lz -lpthread
//   ./aria-units kiwami/tests/aria
#include "aria/madeup.h"
#include "kiwami/aria/rom.h"
#include "kiwami/aria/romfile.h"
#include "nds/nitro.h"
#include <algorithm>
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
	for (int i = 0; i < 343; i++) CHECK(r->collision(i).tiles.empty() == !r->rooms[(size_t)i].solid);
	printf("aria-units: the USA release's tables checked\n");
}

int main(int argc, char** argv)
{
	testDir = argc > 1 ? argv[1] : "kiwami/tests/aria";
	testTables();
	testDamaged();
	testFile();
	const char* rom = getenv("ARIA_ROM");
	if (rom && *rom) testRealRom(rom);
	else printf("aria-units: the real ROM's tables skipped, no ARIA_ROM\n");
	printf("aria-units: %d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}
