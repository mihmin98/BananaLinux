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
	rooms.push_back({ 2, 6, 20, 16, 1, true, {}, { { 2100, 180, ENT_ITEM, 3, 0, 50, 7 } }, {}, false, false });
	rooms.push_back({ 3, 48, 2, 1, 16, false, {}, { { 90, 3000, ENT_ITEM, 2, 0, 51, 3 } }, {}, false, false });
	for (int a = 4; a < REALM; a++) rooms.push_back({ a, 26 + a, 30, 1, 1, false, {}, {}, {}, false, false });	// (no area is empty in the game)
	rooms.push_back({ REALM, 10, 38, 3, 2, false, {}, { { 600, 300, ENT_ITEM, 4, 0, 52, 9 } }, {}, false, false });
	m.map(rooms);
	m.edge(6, 20, true, Edge::BREAKABLE);
	m.w8(0x081183B0 + 2 * 5, 6); m.w8(0x081183B1 + 2 * 5, (uint32_t)-20);
	write("rom.gba", m.rom);
	const std::string sha1 = banana::nds::nitro::sha1Hex(m.rom.data(), m.rom.size());
	std::ofstream(out + "/sha1") << sha1 << "\n";
	m.rom.back() ^= 1;
	write("other.gba", m.rom);
	std::ofstream(out + "/rules.txt") << "aria-rules 1\nrom " << sha1 << "\ngate 2 B 8\nway -1 0 0 w1:02 w2 i20\nway 0 0 1 w3 i1\nway 0 1 2 w4 w5 i40 i41\n"
		"way 1 0 0 w1:02 w2 i20\nway 2 0 0 w1:02 w2 i20\nway 2 1 3 i42\nway 3 0 2 w4\n";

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
	moment("step", [&](madeup::Ram& r) { castle(r); at(r, 40, 100); });	// (within the first screen)
	moment("broken", [&](madeup::Ram& r) { castle(r); r.bit(0x33C, 5); });
	moment("picked", [&](madeup::Ram& r) { castle(r); r.bit(0x360, 20); });	// (the first room's item)
	moment("tall", [&](madeup::Ram& r) { castle(r); for (int y = 2; y < 18; y++) see(r, 48, y); r.playing(3, 0); at(r, 100, 256 * 9 + 100); });
	moment("realm", [&](madeup::Ram& r) { castle(r); r.playing(REALM, 0); at(r, 300, 300); });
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
