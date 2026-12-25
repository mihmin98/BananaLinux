#pragma once
// banana-ui (kiwami): the Aria of Sorrow companion's pages, drawn for the game panel with the companions' look (draw.h):
// the page's title and a line under it, Menu in the corner, and the tabs along the bottom, from one table of pages. Each
// page's drawing is in a file of its own (page_*.cpp).
#include "draw.h"
#include "host.h"
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace banana::kiwami::aria
{
	enum class Page : uint8_t { MAP, NOW, SOULS, ENEMIES, GEAR, PROGRESS, BOSSES, RUSH, COUNT };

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
		bool wantsEnemies() const;			// the enemies' slots of the game's memory are looked at

	private:
		struct Tab { Page page; const char* name; void (Pages::*draw)(); };
		static const std::vector<Tab>& tabs(Mode m);	// a mode's pages, the first one first
		bool looksSame(const State& a, const State& b) const;	// the page shown draws both alike

		Canvas c;
		Data d;
		Page page = Page::MAP;
		bool closing = false;
		bool playing() const { return d.rom && d.state && d.state->mode != Mode::WAITING; }

		void header(const std::string& title, const std::string& sub, bool rawTitle = false, float width = 482);
		void dock();
		void waiting();
		static int list(Page p, int area) { return (int)p * 4 + area; }	// a list's number (Canvas::beginList)

		// Map (page_map.cpp)
		void map();
		void mapNearView();
		void mapPicture();
		void mapLegend(float x);
		void castle(float x, float y, float w, float h, float fromX, float fromY);
		void areaTapped(int area);
		bool roomSeen(int room) const;			// a cell of it is on the game's map
		bool cellShown(int x, int y) const;		// of the castle: been in, or everything is shown
		int roomNear(float x, float y) const;	// Rom::rooms' index, -1 none
		bool mapNear = false;
		int mapRoom = -1, mapArea = -1;			// the room picked, the area lit
		bool mapFollow = true, mapCentred = false;	// near: with the player until it is dragged; put on what it opens on
		float mapX = 0, mapY = 0;				// near: the castle's px at the view's corner
		rnds::TexPtr mapTex;
		std::vector<uint64_t> mapKey;			// what mapTex was made from

		// inside a room, over Map (page_room.cpp)
		void insideRoom();
		void openRoom(int room);
		bool canOpen(int room) const;
		void roomPicture(int width, int height, float k);
		std::string needs(size_t placed) const;	// what getting an item takes, in words
		int roomOpen = -1;						// Rom::rooms' index
		rnds::TexPtr roomTex;
		std::tuple<int, float, bool> roomKey;	// what roomTex was made from

		// Now (page_now.cpp)
		void now();
		void openNow(int area);					// -1: the whole castle
		void showOnMap(int room, bool exact);	// the room, or only its area
		std::string roomName(int room) const;	// "The Arena, room 12"
		int nowArea = -1;

		// Souls (page_souls.cpp)
		void souls();
		void openSoul(int soul);
		void soulOnMap(int soul);				// where it can be had
		std::string areasOf(const std::vector<int>& rooms) const;
		int soulKind = 0, soulPicked = 0;		// (Rom::souls' index)

		// Enemies (page_enemies.cpp)
		void enemies();
		void openEnemy(int enemy);
		void foeHp(float x, float y, float w, float h);		// the HP of foe: a bar, and under it in numbers
		float attributes(const char* what, uint16_t bits, float x, float y, float right);	// gives where the next line is
		void rowShown(int enemy);				// the list scrolled for it to be in sight
		bool followFoes(const State* was, const State& s);
		bool followFight(bool was, bool is);
		int enemyPicked = 0;					// Rom::enemies' index
		bool enemyFollow = true;				// it is the boss fought, or the one last hit, until another is picked
		std::optional<Foe> foe;					// that one
		struct Before { Page page; int room, area; };
		std::optional<Before> beforeFight;		// what a fight took the place of

		// Gear (page_gear.cpp)
		void gear();
		int gearTab = 0;		// weapons, armor, items

		// Progress (page_progress.cpp)
		void progress();
		void bossList(float x, float y, float w, float h);

		// Julius' and Boss Rush's (page_modes.cpp)
		void juliusPanel();
		void bossesPage();
		void rush();
	};

	// numbers as the pages write them: 14 520
	std::string grouped(long long n);
	std::string chance(const Odds& o);
}
