#pragma once
// The game's work RAM for the Aria of Sorrow companion's tests: written by address (without the 0x02000000), it answers
// the reader's READ_CORE_MEMORY lines as RetroArch does, and takes a save's progress from save-facts.py's files.
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace madeup
{
	struct Ram
	{
		std::vector<uint8_t> b = std::vector<uint8_t>(0x40000);
		void clear() { b.assign(b.size(), 0); }
		void w8(uint32_t a, uint32_t v) { b[a] = (uint8_t)v; }
		void w16(uint32_t a, uint32_t v) { w8(a, v); w8(a + 1, v >> 8); }
		void w32(uint32_t a, uint32_t v) { w16(a, v); w16(a + 2, v >> 16); }
		void bit(uint32_t a, int i) { b[a + (uint32_t)i / 8] |= (uint8_t)(1 << (i & 7)); }

		// a game under way in a room, nothing equipped
		void playing(int area, int room)
		{
			w8(0x10, 4);
			w8(0x9E, (uint32_t)area);
			w8(0x9F, (uint32_t)room);
			for (uint32_t a : { 0x13268, 0x1326C, 0x1326D }) w8(a, 0xFF);
			w8(0x13279, 1); w16(0x1327A, 320); w16(0x1327E, 320); w16(0x1327C, 80); w16(0x13280, 80);
		}

		std::string answer(const std::string& requests) const
		{
			std::istringstream in(requests);
			std::string out, line;
			while (std::getline(in, line))
			{
				unsigned a;
				int n;
				if (sscanf(line.c_str(), "READ_CORE_MEMORY %x %d", &a, &n) != 2) continue;
				char t[32];
				snprintf(t, sizeof t, "READ_CORE_MEMORY %x", a);
				out += t;
				for (int i = 0; i < n; i++) { snprintf(t, sizeof t, " %02x", b[a - 0x02000000 + (unsigned)i]); out += t; }
				out += '\n';
			}
			return out;
		}

		bool progress(const std::string& file)
		{
			std::ifstream f(file);
			std::string line, key;
			if (!std::getline(f, line) || line != "# aria progress 1") return false;
			while (std::getline(f, line))
			{
				std::istringstream in(line);
				in >> key;
				unsigned long long v;
				int n;
				if (key == "hard") { in >> n; w8(0xA1, n ? 0x10 : 0); }
				else if (key == "bosses") { in >> std::hex >> v; w16(0x37E, (uint32_t)v); }
				else if (key == "warps") { in >> std::hex >> v; w8(0x378, (uint32_t)v); }
				else if (key == "row")
				{
					in >> n >> std::hex >> v;
					w32(0xB4 + 8 * (uint32_t)n + 4, (uint32_t)v);
					w32(0xB4 + 8 * (40 + (uint32_t)n) + 4, (uint32_t)(v >> 32));
				}
				else while (in >> n)
				{
					if (key == "flags") bit(0x33C, n);
					else if (key == "taken") bit(0x360, n);
					else if (n >= 114) bit(0x13396, n - 114);		// (souls: by kind, a half byte each, an ability a bit)
					else
					{
						const uint32_t at = n < 55 ? 0x1331C : n < 79 ? 0x13354 : 0x1336E, i = (uint32_t)(n - (n < 55 ? 0 : n < 79 ? 55 : 79));
						b[at + i / 2] |= (uint8_t)(1 << (i & 1 ? 4 : 0));
					}
				}
			}
			return true;
		}
	};
}
