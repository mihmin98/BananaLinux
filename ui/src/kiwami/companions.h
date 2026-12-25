#pragma once
// banana-ui (kiwami): the fork's companions behind upstream's hooks, so that each keeps to its own folder and main.cpp
// and settings.h name none of them.
// Companions is what main.cpp holds for the game running (its gbGame lines): each call goes to the fork's companion
// that has the game. PanelSwitch is the type of Settings' gbaPanel: upstream's gba::Panel with the fork's panels beside
// it, every member upstream calls going to whichever is open (upstream's first). A panel of the fork's opens when
// Settings attaches the game's panel (gbaAttach) with a host handed over just before (pending), once.
#include "../gba/panel.h"
#include "gbpk/panel.h"
#include <istream>
#include <memory>
#include <mutex>
#include <string>

namespace banana { class Settings; }
namespace banana::kiwami::gbpk { class Game; class Host; }

namespace banana::kiwami
{
	class Companions
	{
	public:
		Companions();
		~Companions();

		// a game starts (panel: the game panel is on; taken: upstream's Pokémon or game companion has the game): a
		// companion of the fork's opens when the game is one of its own and its row in settingsConf is on, with the
		// reply pipe at outPath when outFd has none (-1). The last game's is closed first.
		void open(bool panel, const std::string& system, const std::string& rom, const std::string& settingsConf, bool taken,
			const char* outPath, int& outFd);
		// the game panel opens (outFd: the reply pipe; data: the data folder)
		void attach(int outFd, const std::string& data);
		// one of the fork's has the game: requests() are its reads, and feed() takes the replies (false: upstream's)
		bool active() const;
		std::string requests(double nowMs);
		bool feed(const char* data, size_t n);
		// the game ended: the panel lets go of the companion under the lock, then the companion goes
		void release(Settings& view, std::mutex& uiLock);
		void close();
		// the headless script's verbs (true: op was one of them): gbpk/game.h
		static bool script(const std::string& op, std::istream& args, Settings& s, const std::string& out, double now);

	private:
		std::unique_ptr<gbpk::Game> gb;
	};

	class PanelSwitch
	{
	public:
		// a Game Boy game's host, for the next open (null: none); Game::attach hands it over before Settings attaches
		static void pending(gbpk::Host* host);

		void open(gba::Host* host, pkmn::Companion* comp, const gba::Panel::Look& look);
		void close() { gba.close(); gb.close(); }
		bool active() const { return gba.active() || gb.active(); }
		bool pagesShown() const { return gba.active() ? gba.pagesShown() : gb.pagesShown(); }
		bool update(double nowMs) { return gba.active() ? gba.update(nowMs) : gb.update(nowMs); }
		void draw() { if (gba.active()) gba.draw(); else gb.draw(); }
		void touch(bool down, int x, int y, double nowMs) { if (gba.active()) gba.touch(down, x, y, nowMs); else gb.touch(down, x, y, nowMs); }
		void touchMove(int x, int y, double nowMs) { if (gba.active()) gba.touchMove(x, y, nowMs); else gb.touchMove(x, y, nowMs); }
		void showPages(double nowMs) { if (gba.active()) gba.showPages(nowMs); else gb.showPages(nowMs); }
		void showMenu() { if (gba.active()) gba.showMenu(); else gb.showMenu(); }
		void toggle(double nowMs) { if (gba.active()) gba.toggle(nowMs); else gb.toggle(nowMs); }
		int badge() const { return gba.active() ? gba.badge() : gb.badge(); }
		std::string view() const { return gba.active() ? gba.view() : gb.view(); }
		int ready() const { return gba.active() ? gba.ready() : gb.ready(); }
		std::string title() const { return gba.active() ? gba.title() : gb.title(); }
		// the Game Boy panel is the one open: Back (the button beside F, which a Game Boy game has no use for) switches
		// it between the menu and the pages, as Back's Companion job does in a GBA game (a hook in Settings::gameButton)
		bool gameBoy() const { return !gba.active() && gb.active(); }

	private:
		gba::Panel gba;
		gbpk::Panel gb;
	};
}
