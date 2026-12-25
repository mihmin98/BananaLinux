#pragma once
// banana-ui (kiwami): the fork's companions behind upstream's hooks, so that each keeps to its own folder and main.cpp
// and settings.h name none of them.
// Companions is what main.cpp holds for the game running (its gbGame lines): each call goes to the fork's companion
// that has the game. PanelSwitch is the type of Settings' gbaPanel: upstream's gba::Panel with the fork's panels beside
// it, every member upstream calls going to whichever is open (upstream's first). A panel of the fork's opens when
// Settings attaches the game's panel (gbaAttach) with a host handed over just before (pending), once.
// PanelSwitch came from gbpk/panel.h and keeps its licence, this file and companions.cpp with it: GNU GPL version 3 with
// PokeDaisy's additional term under section 7(b), gbpk/LICENSE and gbpk/NOTICE. SPDX-License-Identifier: GPL-3.0-only
#include "../gba/panel.h"
#include "aria/panel.h"
#include "gbpk/panel.h"
#include <cstddef>
#include <istream>
#include <memory>
#include <mutex>
#include <string>

namespace banana { class Settings; }
namespace banana::gcomp { class Engine; }
namespace banana::kiwami::gbpk { class Game; class Host; }
namespace banana::kiwami::aria { class Game; }

namespace banana::kiwami
{
	class Companions
	{
	public:
		Companions();
		~Companions();

		// a game starts (panel: the game panel is on; taken: upstream's Pokémon or game companion has the game): a
		// companion of the fork's opens when the game is one of its own and its row in settingsConf is on, with the
		// reply pipe at outPath when outFd has none (-1). The last game's is closed first. Aria of Sorrow's opens whether
		// or not upstream's has the game too: it takes the game over from upstream's once it knows the ROM.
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
		// the ROM is Aria of Sorrow's by its header: with its row on it starts in RetroArch though GBA DS has the Game Boy
		// Advance list, as GBA DS's line gets no game panel (main.cpp's gbaRunFor)
		static bool knowsAria(const std::string& rom);
		// the headless script's verbs (true: op was one of them): gbpk/game.h, aria/game.h
		static bool script(const std::string& op, std::istream& args, Settings& s, const std::string& out, double now);

	private:
		std::unique_ptr<gbpk::Game> gb;
		std::unique_ptr<aria::Game> ar;
	};

	class PanelSwitch
	{
		// f of the panel that is open (upstream's when none is); before the members whose types come from it
		template<class S, class F> static auto with(S& s, F f) { return s.gb.active() ? f(s.gb) : s.ar.active() ? f(s.ar) : f(s.gba); }

	public:
		// generic: Settings' game companion, put aside for this game (null) when a companion of the fork's takes over
		explicit PanelSwitch(gcomp::Engine*& generic) : generic(generic) {}

		// a game's host, for the next open (null: none); the Game's attach hands it over before Settings attaches
		static void pending(gbpk::Host* host);
		static void pending(aria::Host* host);
		static void pending(std::nullptr_t) { pending((gbpk::Host*)nullptr); }

		void open(gba::Host* host, pkmn::Companion* comp, const gba::Panel::Look& look);
		void close() { gba.close(); gb.close(); ar.close(); }
		bool active() const { return gba.active() || gb.active() || ar.active(); }
		bool pagesShown() const { return with(*this, [](auto& p) { return p.pagesShown(); }); }
		bool update(double nowMs);
		void draw() { with(*this, [](auto& p) { p.draw(); }); }
		void touch(bool down, int x, int y, double nowMs) { with(*this, [&](auto& p) { p.touch(down, x, y, nowMs); }); }
		void touchMove(int x, int y, double nowMs) { with(*this, [&](auto& p) { p.touchMove(x, y, nowMs); }); }
		void showPages(double nowMs) { with(*this, [&](auto& p) { p.showPages(nowMs); }); }
		void showMenu() { with(*this, [](auto& p) { p.showMenu(); }); }
		void toggle(double nowMs) { with(*this, [&](auto& p) { p.toggle(nowMs); }); }
		int badge() const { return with(*this, [](auto& p) { return p.badge(); }); }
		std::string view() const { return with(*this, [](auto& p) { return p.view(); }); }
		int ready() const { return with(*this, [](auto& p) { return p.ready(); }); }
		std::string title() const { return with(*this, [](auto& p) { return p.title(); }); }
		// the Game Boy panel is the one open: Back (the button beside F, which a Game Boy game has no use for) switches
		// it between the menu and the pages, as Back's Companion job does in a GBA game (a hook in Settings::gameButton)
		bool gameBoy() const { return !gba.active() && gb.active(); }

	private:
		gba::Panel gba;
		gbpk::Panel gb;
		aria::Panel ar;
		gcomp::Engine*& generic;
	};
}
