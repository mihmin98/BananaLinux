#pragma once
// banana-ui (kiwami): the file a GBA game was started from, for the Aria of Sorrow companion: the game itself, or the
// one in its .zip or .7z; and whether it is the release the companion reads, by the whole file's SHA-1.
#include <cstdint>
#include <string>
#include <vector>

namespace banana::kiwami::aria
{
	// the ROM; empty when it can't be read or is over 32 MB, a GBA cartridge's most
	std::vector<uint8_t> readRom(const std::string& path);
	// its first bytes, no more of an archive unpacked than it takes; empty when it can't be read
	std::vector<uint8_t> readHeader(const std::string& path);
	// the header's title and code are the game's (its hacks and randomizers keep them)
	bool isAria(const std::vector<uint8_t>& header);
	// the USA release; sha1 (may be null) gets what the file's is
	bool isUsa(const std::vector<uint8_t>& rom, std::string* sha1);
}
