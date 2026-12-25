#pragma once
// banana-ui (kiwami): the data behind the Aria of Sorrow companion's pages. The player's ROM is read and checked once, on
// a thread of its own, while the game starts; until its SHA-1 is the USA release's nothing is asked of the game and
// nothing is taken from another companion. Then each set of the game's memory (reader.h) becomes a State, and what can be
// got now is worked out again when something it depends on changed.
// The menu's loop sends the reads and feeds the replies; the panel takes the newest data on the thread that draws.
#include "reader.h"
#include "rules.h"
#include "spoilers.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace banana::kiwami::aria
{
	// what the pages draw from
	struct Data
	{
		std::shared_ptr<const Rom> rom;
		std::shared_ptr<const State> state;		// null: nothing read yet
		std::shared_ptr<const Reach> reach;		// null without the rules, and in the modes that have no Now
		std::shared_ptr<const Now> now;
		Spoilers spoilers = Spoilers::HIDDEN;
		bool noMemory = false;					// the emulator doesn't give the game's memory
	};

	class Host
	{
	public:
		Host(std::string romPath, Spoilers spoilers);
		~Host();		// (waits for the ROM's reading to end)
		Host(const Host&) = delete;
		Host& operator=(const Host&) = delete;

		// the ROM: 0 being read, 1 the USA release, -1 it couldn't be read, -2 another one
		int ready() const { return status; }

		// the menu's loop: nothing asked or taken before the ROM is ready
		std::string requests(double nowMs);
		bool feed(const char* data, size_t n);

		// the drawing thread: true with the newest data when it is newer than the last taken
		bool take(Data& out);
		void want(bool enemies) { wantEnemies = enemies; }		// the enemies' slots too, or no more

	private:
		std::string path;
		std::atomic<int> status{ 0 };
		std::atomic<bool> wantEnemies{ false };
		std::thread loader;
		Reader reader;
		uint64_t serial = 0;
		std::shared_ptr<const Rules> rules;		// (these two: written by the loader before ready() is 1)
		std::shared_ptr<const Rom> rom;
		std::mutex m;							// what follows
		Data newest;
		bool fresh = false;
		void load();
		void took(const Memory& mem);
	};
}
