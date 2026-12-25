#pragma once
// banana-ui (kiwami): the Aria of Sorrow companion's pages, drawn for the game panel with the companions' look (draw.h):
// the page's title and a line under it, Menu in the corner, and the tabs along the bottom, from one table of pages. Each
// page's drawing is in a file of its own (page_*.cpp).
#include "draw.h"
#include "host.h"
#include <string>
#include <vector>

namespace banana::kiwami::aria
{
	enum class Page : uint8_t { GEAR, COUNT };

	class Pages
	{
	public:
		explicit Pages(const gba::Panel::Look& look) : c(look) {}

		bool setData(const Data& data);		// true: what shows is different
		bool update(double nowMs) { return c.update(nowMs); }	// true: a list moved
		void draw();

		// in the panel's px; true: draw again
		bool touchDown(int x, int y, double nowMs) { return c.touchDown(x, y, nowMs); }
		bool touchMove(int x, int y, double nowMs) { return c.touchMove(x, y, nowMs); }
		bool touchUp(int x, int y, double nowMs) { return c.touchUp(x, y, nowMs); }
		bool takeClose() { const bool was = closing; closing = false; return was; }	// Menu was tapped

		void show(Page p);
		std::string name() const;			// (tests) the page shown, "Waiting" without a game under way
		bool wantsEnemies() const { return false; }		// the enemies' slots of the game's memory are looked at

	private:
		struct Tab { Page page; const char* name; void (Pages::*draw)(); };
		static const std::vector<Tab>& tabs(Mode m);	// a mode's pages, the first one first
		static bool looksSame(Page p, const State& a, const State& b);	// the page draws both alike

		Canvas c;
		Data d;
		Page page = Page::GEAR;
		bool closing = false;
		bool playing() const { return d.rom && d.state && d.state->mode != Mode::WAITING; }

		void header(const std::string& title, const std::string& sub, bool rawTitle = false);
		void dock();
		void waiting();
		static int list(Page p, int area) { return (int)p * 4 + area; }	// a list's number (Canvas::beginList)

		// Gear (page_gear.cpp)
		void gear();
		int gearTab = 0;		// weapons, armor, items
	};

	// numbers as the pages write them: 14 520
	std::string grouped(long long n);
}
