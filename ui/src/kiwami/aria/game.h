#pragma once
// banana-ui (kiwami): the Castlevania: Aria of Sorrow companion for the game running: what the dispatcher
// (../companions.h) holds of it for main.cpp's hooks. At a game's launch it decides whether there is one, makes the pipe
// for RetroArch's replies when no other companion did, and hands its host (host.h) to the panel.
// MIT, as the rest of the fork outside gbpk/.
#include "host.h"
#include <istream>
#include <memory>
#include <mutex>
#include <string>

namespace banana { class Settings; }

namespace banana::kiwami::aria
{
	class Game
	{
	public:
		// a game starts: the companion when the game panel is on, the system is gba, its row (kiwami_aria_companion in
		// settingsConf) is on and the ROM's header is the game's. The ROM is read and checked from then on
		void open(bool panel, const std::string& system, const std::string& rom, const std::string& settingsConf, const char* outPath, int& outFd);
		void attach(int outFd);			// the game panel opens
		// the ROM is the USA release: the reads and the replies are this companion's from now on
		bool active() const { return host && host->ready() == 1; }
		std::string requests(double nowMs) { return active() ? host->requests(nowMs) : ""; }
		bool feed(const char* data, size_t n) { return active() && host->feed(data, n); }
		void release(Settings& view, std::mutex& uiLock);	// the game ended: the panel lets go of the host, then it goes
		void close();

		// the headless script's verbs (true: op was one of them):
		//   ariapanel <screen> <settings.conf> <rom>: the game panel as for that game, its row and the spoilers read
		//     from that file (upstream's gcpanel before it: with the generic companion there too)
		//   ariahost: waits (up to 10 s) for the ROM's reading
		//   ariafeed <file>: the reads answered from a copy of the game's work RAM (256 KB), then the panel updated
		static bool script(const std::string& op, std::istream& args, Settings& s, double now);

	private:
		std::unique_ptr<Host> host;
	};
}
