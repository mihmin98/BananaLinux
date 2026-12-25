#pragma once
// banana-ui (kiwami): how the Aria of Sorrow companion's pages draw and are touched: the companions' look (boxes, the
// theme's text, chips, bars, scrolling lists, areas to tap) on the menu's Backend, following upstream's nds/pages.cpp.
// Boxes and lines of text are made once and kept as textures. Everything is in CSS px of a 640x480 screen, scaled to the
// panel.
// A line of text is looked up in the menu's translations unless it is raw: the game's own words, or put together here.
// KIWAMI_ARIA_TRACE=1 writes every text drawn to the log (the tests').
#include "../../gba/panel.h"
#include "../../settings_draw.h"
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace banana::kiwami::aria
{
	using rnds::Color;

	class Canvas
	{
	public:
		explicit Canvas(const gba::Panel::Look& look);

		// ---- a frame, within the one the caller began
		void begin();		// the screen's background; the touch areas start anew
		void end();			// what the finger is on, lit; what wasn't drawn for long let go of

		// ---- drawing
		const SPal& pal() const { return p; }
		bool light() const { return look.light; }
		float X(float v) const { return v * s; }				// CSS px to the panel's
		Color good() const { return Color::hex(light() ? 0x2c8a3c : 0x58d068); }
		Color warn() const { return Color::hex(light() ? 0xa86c00 : 0xf8c030); }
		Color bad() const { return Color::hex(light() ? 0xc23a2c : 0xf06858); }
		Color accent() const { return light() ? p.onPickAccent : p.accent; }	// (text in the accent: its dark amber on paper)
		Color track() const;									// a bar's empty part
		bool visible(float y, float h) const { return y + h > clipY0 && y < clipY1; }
		void fill(float x, float y, float w, float h, const Color& c);
		// kinds: bubble a page's panel, hero the one that matters most, slot a row, pick the row or tab picked, back the
		// corner's button, dock and tab the bottom's; chip a small label on tint
		void box(const std::string& kind, float x, float y, float w, float h, uint32_t tint = 0);
		// maxW > 0: cut with an ellipsis to fit. Returns its width
		float text(const std::string& t, bool medium, float size, float x, float top, const Color& c, bool raw = false, float maxW = 0);
		float textR(const std::string& t, bool medium, float size, float right, float top, const Color& c, bool raw = false, float maxW = 0);
		float textC(const std::string& t, bool medium, float size, float middle, float top, const Color& c, bool raw = false, float maxW = 0);
		float measure(const std::string& t, bool medium, float size, bool raw = false);
		float fitting(const std::string& t, bool medium, float size, float width, bool raw = false);	// size, or down to 11 for it to fit
		// wrapped at spaces; returns the height it took
		float wrap(const std::string& t, float size, float x, float top, float width, int maxLines, const Color& c, bool raw = false);
		float chip(const std::string& label, uint32_t rgb, float x, float y, bool raw = false);	// returns its width
		void bar(float x, float y, float w, float h, float part, const Color& c);
		void blocks(float x, float y, float w, float h, float part, const Color& c);	// an HP bar in blocks
		void button(const std::string& label, bool picked, float x, float y, float w, float h, std::function<void()> act);

		// ---- touch
		void hit(float x, float y, float w, float h, std::function<void()> act, bool lights = true);	// (lit while the finger is on it)
		// a list: what is drawn between the two moves with the finger, clipped to the area. Returns where its top is now;
		// bottom: where its content ended
		float beginList(int id, float x, float y, float w, float h);
		void endList(int id, float bottom);
		float listAt(int id) const { auto i = lists.find(id); return i == lists.end() ? 0 : i->second.y; }
		void setList(int id, float y) { lists[id].y = y; stopFling(); }	// (kept within its content when it is drawn)
		// an area dragged both ways (the map near): moved(dx, dy) in CSS px since the last call
		void drag(float x, float y, float w, float h, std::function<void(float, float)> moved);

		// true: draw again. In the panel's px
		bool touchDown(int x, int y, double nowMs);
		bool touchMove(int x, int y, double nowMs);
		bool touchUp(int x, int y, double nowMs);
		bool update(double nowMs);		// a list flung on
		float tapX() const { return upX; }	// where the last tap ended, for an area that needs it
		float tapY() const { return upY; }

		rnds::Backend* backend() const { return look.be; }
		int width() const { return look.w; }
		int height() const { return look.h; }

	private:
		struct Cached { rnds::TexPtr tex; int ox = 0, oy = 0; float w = 0; uint64_t used = 0; bool drawn = false; };
		struct List { float y = 0, max = 0, vx = 0, vy = 0, vw = 0, vh = 0; bool shown = false; };
		struct Hit { float x, y, w, h; std::function<void()> act; bool lights; };
		struct Drag { float x = 0, y = 0, w = 0, h = 0; std::function<void(float, float)> moved; };
		gba::Panel::Look look;
		float s;
		SPal p;
		std::shared_ptr<rnds::Font> regular, mediumFont;
		std::unordered_map<std::string, Cached> cache, glass;
		std::unordered_map<std::string, std::vector<std::string>> wrapped;
		uint64_t frame = 1;
		bool trace;
		float clipY0 = 0, clipY1 = 480;
		std::vector<Hit> hits;
		std::map<int, List> lists;
		Drag area;
		bool down = false, dragging = false, onArea = false, stopTap = false, lit = false;
		float downX = 0, downY = 0, lastX = 0, lastY = 0, upX = 0, upY = 0, startList = 0;
		Hit press{};
		int listDown = -1, flung = -1;
		float speed = 0;					// of the list flung, CSS px a ms
		double flungAt = -1;
		std::vector<std::pair<double, float>> trail;	// where the finger was in the last 100 ms

		void stopFling() { flung = -1; speed = 0; flungAt = -1; }
		bool glassBox(const std::string& kind, float x, float y, float w, float h);
		rnds::TextLine layout(const std::string& t, const rnds::TextStyle& st, bool raw, float maxW) const;
		Cached& line(const std::string& t, bool medium, float size, bool raw, float maxW, bool draw);
		void put(const Cached& c, float x, float y, const Color& tint);
	};

	// the colours of the kinds of things: souls' and items'
	uint32_t soulColour(int kind);
	uint32_t itemColour(int kind, int index);
}
