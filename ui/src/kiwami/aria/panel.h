#pragma once
// banana-ui (kiwami): the Aria of Sorrow companion on the game panel, as upstream's gba::Panel shows the Pokémon one:
// its pages (pages.h) or the panel's menu, switched by the corner, the Companion button and F. Settings' gbaPanel
// (kiwami::PanelSwitch, ../companions.h) holds it. It opens with the game, and takes the panel only once the ROM is
// confirmed: until then the panel is whoever's it was.
#include "pages.h"
#include "host.h"
#include "../../gba/panel.h"
#include <memory>
#include <string>

namespace banana::kiwami::aria
{
	class Panel
	{
	public:
		void open(Host* h, const gba::Panel::Look& l) { close(); host = h; look = l; onPages = true; }
		void close() { pages.reset(); host = nullptr; }		// (before the host goes)
		bool active() const { return (bool)pages; }
		bool pagesShown() const { return pages && onPages; }
		bool update(double nowMs);		// true: draw again
		void draw() { if (pagesShown()) pages->draw(); }
		void touch(bool down, int x, int y, double nowMs);
		void touchMove(int x, int y, double nowMs) { if (pagesShown() && pages->touchMove(x, y, nowMs)) again = true; }
		void showPages(double) { onPages = true; }
		void showMenu() { onPages = false; }
		void toggle(double) { onPages = !onPages; }
		int badge() const { return 0; }
		std::string view() const { return !pages ? "" : onPages ? "pages:" + pages->name() : "game"; }	// (tests)
		int ready() const { return host ? host->ready() : 0; }
		std::string title() const { return pages ? "Castlevania: Aria of Sorrow" : ""; }

	private:
		Host* host = nullptr;
		gba::Panel::Look look;
		std::unique_ptr<Pages> pages;
		bool onPages = true, again = false;
	};
}
