#pragma once
// banana-ui (kiwami): the Game Boy Pokémon companion on the game panel, as upstream's gba::Panel shows the GBA one: the
// DS companion's pages (nds/pages.h) with gbpk::Host's data, switched with the panel's menu the same way (the corner,
// the back button, F the menu). They show first: "Reading your game" till the ROM's data is read, "No game data" when
// it can't be, "Not supported" alone for a release the companion doesn't know. A battle starting shows the Battle
// page, its end the Party page.
// Settings' gbaPanel (kiwami::PanelSwitch, ../companions.h) holds it beside upstream's gba::Panel, and opens it with the
// host that game.h's Game::attach handed over.
// Copyright (C) 2026 Lidor Itzhari (PokeDaisy) and the kiwami fork's contributors. GNU GPL version 3 with PokeDaisy's
// additional term under section 7(b): LICENSE and NOTICE in this folder. SPDX-License-Identifier: GPL-3.0-only
// Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy
#include "../../gba/panel.h"
#include "../../nds/pages.h"
#include <memory>
#include <string>

namespace banana::kiwami::gbpk
{
	class Host;

	class Panel
	{
	public:
		void open(Host* host, const gba::Panel::Look& look);	// the pages show at once
		void close();		// (before the host goes)
		bool active() const { return host && pages; }
		bool pagesShown() const { return active() && onPages; }
		bool update(double nowMs);
		void draw();
		void touch(bool down, int x, int y, double nowMs);
		void touchMove(int x, int y, double nowMs);
		void showPages(double nowMs);
		void showMenu() { onPages = false; }
		void toggle(double nowMs) { if (pagesShown()) showMenu(); else showPages(nowMs); }
		int badge() const;
		std::string view() const;	// (tests) "pages:<page>", "game" (the menu) or "" without a game
		int ready() const;			// (tests) 1 read, -1 couldn't be, -2 not supported, 0 not yet (or no game)
		std::string title() const;

	private:
		Host* host = nullptr;
		std::unique_ptr<nds::Pages> pages;
		bool onPages = true, inBattle = false;
	};
}
