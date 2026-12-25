// The made-up game kiwami/tests/aria-ui.sh shows on the panel, written as files, as banana-ui has none of it: a ROM
// (madeup.h) and the same one a byte different, rules of what can be reached in it, and copies of the game's work RAM
// (ram.h) at the moments the tests need. The files are for banana-ui's headless verbs ariapanel and ariafeed.
//   g++ -std=c++17 -I ui/src -o fixture kiwami/tests/aria/fixture.cpp ui/src/nds/nitro.cpp ... && ./fixture <folder> kiwami/tests/aria
#include "madeup.h"
#include "ram.h"
#include "nds/nitro.h"
#include <cstdlib>
#include <functional>

using namespace banana::kiwami::aria;

static std::string out;
static void write(const std::string& name, const std::vector<uint8_t>& b)
{
	std::ofstream f(out + "/" + name, std::ios::binary);
	f.write((const char*)b.data(), (std::streamsize)b.size());
	if (!f) { fprintf(stderr, "fixture: can't write %s/%s\n", out.c_str(), name.c_str()); exit(1); }
}

int main(int argc, char** argv)
{
	if (argc != 3) { fprintf(stderr, "fixture <folder> <kiwami/tests/aria>\n"); return 2; }
	out = argv[1];
	const std::string progress = std::string(argv[2]) + "/progress-";
	madeup::MadeUp m;
	// the four rooms, and past the last of them the widest and the tallest shape a room can have, the first behind a
	// breakable wall; and one of the Chaotic Realm, which has its own place under the castle's map
	std::vector<madeup::Room> rooms = madeup::four();
	rooms[3].exits.push_back({ 4, 1, 0 });
	madeup::Room wide{ 2, 6, 20, 16, 1, true, { { 5, 16, 0 } }, { { 2100, 180, ENT_ITEM, 3, 0, 50, 7 }, { 300, 180, ENT_ITEM, 5 + ABILITY, 0, 53, 5 }, { 700, 180, ENT_ITEM, 5 + GUARDIAN, 0, 54, 1 },
		{ 1100, 180, ENT_ITEM, GOLD, 0, 55, 4 }, { 1500, 180, ENT_ITEM, ARMOR, 0, 56, 30 } }, {}, false, false };
	for (int i = 0; i < 12; i++) wide.entities.push_back({ (int16_t)(200 + 300 * i), 180, ENT_ENEMY, (uint8_t)(20 + i), 0, 0, 0 });
	rooms.push_back(wide);
	// (the first of the castle's bosses, until its bit 11 is set; and an enemy of the widest room)
	rooms.push_back({ 3, 48, 2, 1, 16, false, { { 6, 1, 0 } }, { { 90, 3000, ENT_ITEM, 2, 0, 51, 3 }, { 120, 400, ENT_OBJECT, OBJ_BOSS_SPAWNER, 0, 33, 11 }, { 60, 2000, ENT_ENEMY, 26, 0, 0, 0 } }, {}, false, false });
	for (int a = 4; a < REALM; a++)		// a row of small rooms past the boss, two items in each (no area is empty in the game)
	{
		const uint16_t flag = (uint16_t)(60 + 2 * (a - 4)), item = (uint16_t)(10 + 2 * (a - 4));
		rooms.push_back({ a, 26 + a, 30, 1, 1, false, {}, { { 60, 180, ENT_ITEM, CONSUMABLE, 0, flag, item }, { 160, 180, ENT_ITEM, WEAPON, 0, (uint16_t)(flag + 1), item } }, {}, false, false });
		if (a + 1 < REALM) rooms.back().exits.push_back({ a + 3, 1, 0 });
	}
	rooms.push_back({ REALM, 10, 38, 3, 2, false, {}, { { 600, 300, ENT_ITEM, 4, 0, 52, 9 } }, {}, false, false });
	rooms.push_back({ REALM, 13, 38, 1, 1, false, {}, {}, {}, false, false });
	m.map(rooms);
	m.edge(6, 20, true, Edge::BREAKABLE);
	m.w8(0x081183B0 + 2 * 5, 6); m.w8(0x081183B1 + 2 * 5, (uint32_t)-20);
	write("rom.gba", m.rom);
	const std::string sha1 = banana::nds::nitro::sha1Hex(m.rom.data(), m.rom.size());
	std::ofstream(out + "/sha1") << sha1 << "\n";
	m.rom.back() ^= 1;
	write("other.gba", m.rom);
	std::ofstream(out + "/rules.txt") << "aria-rules 1\nrom " << sha1 << "\ngate 2 B 8\nway -1 0 0 w1:02 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 w5 i40 i41\n"
		"way 1 0 0 w1:02 w2 i20\nway 2 0 0 w1:02 w2 i20\nway 2 1 3 i42 w7\nway 3 0 2 w4\n"
		// the widest room: an ability soul with Flying Armor equipped, an accessory with Undine; the boss's, and past it
		"gate 5 B 2048\nway 3 1 4 i50 i53:30 i54 i55 i56:10 w8\nway 4 0 5 i51 w9\nway 5 0 6 i60 i61 w10\nway 6 0 7 i62 i63 w11\nway 7 0 8 i64 i65 w12\n"
		"way 8 0 9 i66 i67 w13\nway 9 0 10 i68 i69 w14\nway 10 0 11 i70 i71 w15\nway 11 0 12 i72 i73\n";

	// a moment of the game: under way in the castle's first room, and what f changes
	const auto moment = [&](const char* name, const std::function<void(madeup::Ram&)>& f)
	{
		madeup::Ram r;
		r.playing(0, 0);
		f(r);
		write(std::string(name) + ".ram", r.b);
	};
	moment("title", [](madeup::Ram& r) { r.clear(); });
	moment("new", [](madeup::Ram&) {});
	const auto gear = [](madeup::Ram& r)
	{
		r.w8(0x13279, 34); r.w16(0x1327A, 210); r.w16(0x1327C, 90); r.w16(0x1327E, 480); r.w16(0x13280, 200);
		r.w32(0x1328C, 134000); r.w32(0x13290, 14520);
		r.w16(0x131EE, 77); r.w16(0x131F0, 41);
		for (uint32_t i = 0; i < 4; i++) r.w16(0x131F2 + 2 * i, 31 + i);
		r.w8(0x13268, 58); r.w8(0x1326C, 3); r.w8(0x1326D, 40);			// (weapon 58 has the longest name)
		r.w8(0x13269, 3); r.w8(0x1326A, 3); r.w8(0x1326B, 1);
		for (uint32_t i : { 0, 5, 58 }) r.w8(0x132B4 + i, 1);
		r.w8(0x132B4 + 5, 2);
		for (uint32_t i : { 3, 7, 40 }) r.w8(0x132EF + i, 1);
		r.w8(0x13294 + 2, 9); r.w8(0x13294 + 4, 1);
	};
	moment("gear", gear);
	moment("hurt", [&](madeup::Ram& r) { gear(r); r.w16(0x1327A, 60); });
	moment("moved", [&](madeup::Ram& r) { gear(r); r.w32(0x1320C, 300 << 16); });	// (the first room's second screen)
	// the castle: all of the first area but its second room, the two rooms after it, and four cells of the widest
	const auto see = [](madeup::Ram& r, int x, int y)
	{
		const uint32_t a = 0xB4 + 8 * (uint32_t)(x < 32 ? y : CASTLE_H + y) + 4 + (uint32_t)(x % 32) / 8;
		r.w8(a, (uint32_t)(r.b[a] | 1 << x % 8));
	};
	const auto castle = [&](madeup::Ram& r) { gear(r); for (int x = 2; x < 10; x++) see(r, x, 20); };
	const auto at = [](madeup::Ram& r, int x, int y) { r.w32(0x1320C, (uint32_t)(x << 16)); r.w32(0x13210, (uint32_t)(y << 16)); };
	moment("castle", castle);
	moment("walk", [&](madeup::Ram& r) { castle(r); at(r, 300, 100); });
	moment("beaten", [&](madeup::Ram& r) { castle(r); r.w16(0x37E, 1 << 11); });
	// two enemies beaten, the widest room, where both are, never been in; the second one's other room has been
	const auto met = [&](madeup::Ram& r) { gear(r); see(r, 2, 20); see(r, 48, 10); r.w8(0x133A0 + 3, 1 << 0 | 1 << 2); };
	moment("met", met);
	moment("met-seen", [&](madeup::Ram& r) { met(r); see(r, 6, 20); });		// (the same, been in the widest room)
	const auto souls = [&](madeup::Ram& r) { castle(r); r.w8(0x13354, 1); r.w8(0x1336E, 1); };		// (Flying Armor and Undine)
	moment("souls", souls);
	moment("ring", [&](madeup::Ram& r) { souls(r); r.w8(0x1326D, 40); r.w8(0x1331C + 12, 0x02); r.w8(0x133A0 + 7 / 8, 1 << 7); });	// (Bullet 24 twice, enemy 7 beaten)
	moment("noring", [&](madeup::Ram& r) { souls(r); r.w8(0x1326D, 41); r.w8(0x1331C + 12, 0x02); });
	moment("everything", [&](madeup::Ram& r)		// nothing left to get
	{
		souls(r);
		r.w16(0x37E, 0xFFFF);
		for (int i = 0; i < 192; i++) r.bit(0x360, i);
		for (uint32_t i = 0; i < 28; i++) r.w8(0x1331C + i, 0x11);
		for (uint32_t i = 0; i < 12; i++) r.w8(0x13354 + i, 0x11);
		for (uint32_t i = 0; i < 18; i++) r.w8(0x1336E + i, 0x11);
		r.w8(0x13396, 0x3F);
	});
	// enemies in the room, in the slots of the game's memory; a fight with the castle's first boss, whose table says 133
	const auto foe = [](madeup::Ram& r, uint32_t slot, uint32_t enemy, uint32_t hp)
	{
		const uint32_t a = 0x4E4 + 0x84 * (0x1B + slot);
		r.w32(a, 0x08002001 + 16 * enemy); r.w8(a + 0x36, enemy); r.w16(a + 0x34, hp);
	};
	moment("foes", [&](madeup::Ram& r) { souls(r); foe(r, 3, 24, 124); foe(r, 4, 25, 125); });
	moment("hit", [&](madeup::Ram& r) { souls(r); foe(r, 3, 24, 124); foe(r, 4, 25, 50); });
	for (const auto& [name, hp] : { std::pair("fight", 133u), std::pair("half", 60u), std::pair("low", 10u), std::pair("dead", 0xFFF0u) })
		moment(name, [&, hp = hp](madeup::Ram& r) { castle(r); r.w32(0x42C, 2); foe(r, 2, 33, hp); foe(r, 6, 40, 140); });
	// Julius, with one boss beaten, and hurt; Boss Rush before its first fight, in two moments of one, and after it
	const auto julius = [&](madeup::Ram& r) { castle(r); r.w8(0x13266, 1); r.w16(0x37E, 1 << 11); };
	moment("julius", julius);
	moment("julius-new", [&](madeup::Ram& r) { gear(r); r.w8(0x13266, 1); });		// (nothing of the castle seen)
	moment("julius-hurt", [&](madeup::Ram& r) { julius(r); r.w16(0x1327A, 60); });
	moment("julius-fight", [&](madeup::Ram& r) { julius(r); r.w32(0x42C, 2); foe(r, 2, 0x6A, 90); });
	const auto rush = [](madeup::Ram& r, uint32_t clock, uint32_t best) { r.w8(0x4CC, 1); r.w8(0x9E, 77); r.w32(0xAC, 7654321); r.w32(0x1260, clock); r.w32(0xB0, best); };
	moment("rush", [&](madeup::Ram& r) { rush(r, 0, 0); });
	moment("rush-fight", [&](madeup::Ram& r) { rush(r, 11313, 27672); r.w32(0x42C, 2); foe(r, 2, 0x6A, 150); foe(r, 3, 40, 100); });
	moment("rush-later", [&](madeup::Ram& r) { rush(r, 11373, 27672); r.w32(0x42C, 2); foe(r, 2, 0x6A, 30); });
	moment("rush-over", [&](madeup::Ram& r) { rush(r, 11400, 27672); });
	moment("step", [&](madeup::Ram& r) { castle(r); at(r, 40, 100); });	// (within the first screen)
	moment("broken", [&](madeup::Ram& r) { castle(r); r.bit(0x33C, 5); });
	moment("picked", [&](madeup::Ram& r) { castle(r); r.bit(0x360, 20); });	// (the first room's item)
	moment("tall", [&](madeup::Ram& r) { castle(r); for (int y = 2; y < 18; y++) see(r, 48, y); r.playing(3, 0); at(r, 100, 256 * 9 + 100); });
	moment("realm", [&](madeup::Ram& r) { castle(r); r.playing(REALM, 0); at(r, 300, 300); });
	moment("realm-next", [&](madeup::Ram& r) { castle(r); r.playing(REALM, 1); at(r, 100, 100); });
	moment("over", [&](madeup::Ram& r) { gear(r); for (int i = 0; i < 883; i++) see(r, i % 50, 3 + i / 50); r.w8(0x378, 0xFF); });	// (as many cells as the real castle has, the rooms of "castle" among them)
	moment("full", [&](madeup::Ram& r)
	{
		gear(r);
		r.w8(0x13279, 99); r.w32(0x1328C, 9999999); r.w32(0x13290, 9999999);
		for (uint32_t a : { 0x1327A, 0x1327C, 0x1327E, 0x13280 }) r.w16(a, 9999);
		for (uint32_t i = 0; i < 59; i++) r.w8(0x132B4 + i, 9);
		for (uint32_t i = 0; i < 45; i++) r.w8(0x132EF + i, 9);
		for (uint32_t i = 0; i < 32; i++) r.w8(0x13294 + i, 9);
	});
	for (const char* save : { "49", "99" })
		moment(save, [&](madeup::Ram& r) { if (!r.progress(progress + save + ".txt")) { fprintf(stderr, "fixture: no %s%s.txt\n", progress.c_str(), save); exit(1); } });
	return 0;
}
