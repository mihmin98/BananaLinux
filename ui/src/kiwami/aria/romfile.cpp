// banana-ui (kiwami): the Aria of Sorrow companion's ROM file (romfile.h).
#include "romfile.h"
#include "../ra7z.h"
#include "../../nds/nitro.h"
#include "../../zip.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr uint64_t MAX_ROM = 32u << 20;
		constexpr size_t HEADER = 0xC0;
		constexpr char USA[] = "abd71fe01ebb201bcc133074db1dd8c5253776c7";

		bool endsWith(const std::string& s, const char* suf)
		{
			const size_t n = strlen(suf);
			if (s.size() < n) return false;
			for (size_t i = 0; i < n; i++) if (tolower((unsigned char)s[s.size() - n + i]) != suf[i]) return false;
			return true;
		}
		// the game in an archive: its first .gba, as upstream's companions take it
		int pickGame(const std::vector<rnds::ZipMember>& ms)
		{
			for (size_t i = 0; i < ms.size(); i++) if (endsWith(ms[i].name, ".gba") && ms[i].size <= MAX_ROM) return (int)i;
			return -1;
		}
		// limit bytes of it, or all of it when it is shorter
		std::vector<uint8_t> read(const std::string& path, size_t limit)
		{
			std::vector<uint8_t> out;
			auto keep = [&](const uint8_t* p, size_t n) { out.insert(out.end(), p, p + std::min(n, limit - out.size())); };
			const bool z7 = endsWith(path, ".7z");
			// (a .7z's first bytes come from 7zz, which stops there; the SDK's decoder unpacks all of it)
			if (endsWith(path, ".zip") || (z7 && limit < MAX_ROM))
			{
				bool picked = false;
				const bool all = readZip(path, [&](const std::vector<rnds::ZipMember>& ms) { const int k = pickGame(ms); picked = k >= 0; return k; },
					[&](const uint8_t* p, size_t n) { keep(p, n); return out.size() < limit; });
				if (!picked || (!all && out.size() < limit)) out.clear();
				if (!z7 || !out.empty()) return out;
			}
			if (z7)
			{
				if (ra::read7z(path, pickGame, MAX_ROM, keep) != ra::Unpack::OK) out.clear();
				return out;
			}
			FILE* f = fopen(path.c_str(), "rb");
			if (!f) return out;
			if (fseeko(f, 0, SEEK_END) == 0)
			{
				const long long n = ftello(f);
				if (n > 0 && (uint64_t)n <= MAX_ROM) out.resize((size_t)std::min<long long>(n, (long long)limit));
			}
			if (fseeko(f, 0, SEEK_SET) != 0 || fread(out.data(), 1, out.size(), f) != out.size()) out.clear();
			fclose(f);
			return out;
		}
	}

	std::vector<uint8_t> readRom(const std::string& path) { return read(path, MAX_ROM); }
	std::vector<uint8_t> readHeader(const std::string& path) { return read(path, HEADER); }

	bool isAria(const std::vector<uint8_t>& h)
	{
		return h.size() >= 0xB0 && !memcmp(&h[0xA0], "CASTLEVANIA2A2CE", 16);
	}

	bool isUsa(const std::vector<uint8_t>& rom, std::string* sha1)
	{
		const std::string is = rom.empty() ? "" : nds::nitro::sha1Hex(rom.data(), rom.size());
		if (sha1) *sha1 = is;
		const char* made = getenv("KIWAMI_ARIA_SHA1");	// (the tests' made-up ROM's)
		return !is.empty() && is == (made && *made ? made : USA);
	}
}
