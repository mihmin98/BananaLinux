#include "draw.h"
#include "rom.h"
#include "../../glass.h"
#include "../../lang.h"
#include "../../theme.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr float FLING_MIN = 0.3f, FLING_STOP = 0.02f, FLING_TAP = 0.12f;	// CSS px a ms, as upstream's pages have them
		constexpr double FLING_TAU = 325;		// ms for the speed to fall to 1/e
		constexpr float SLOP = 7;				// a finger that moved less is a tap

		Color argb(uint32_t c) { return Color::hex(c & 0xffffff, (c >> 24) / 255.0f); }
		std::string utf8(const std::u32string& u)
		{
			std::string o;
			for (char32_t c : u)
			{
				if (c < 0x80) o += (char)c;
				else if (c < 0x800) { o += (char)(0xc0 | c >> 6); o += (char)(0x80 | (c & 0x3f)); }
				else if (c < 0x10000) { o += (char)(0xe0 | c >> 12); o += (char)(0x80 | (c >> 6 & 0x3f)); o += (char)(0x80 | (c & 0x3f)); }
				else { o += (char)(0xf0 | c >> 18); o += (char)(0x80 | (c >> 12 & 0x3f)); o += (char)(0x80 | (c >> 6 & 0x3f)); o += (char)(0x80 | (c & 0x3f)); }
			}
			return o;
		}
	}

	uint32_t soulColour(int kind)
	{
		return kind == BULLET ? 0xe0605a : kind == GUARDIAN ? 0x5a8ae8 : kind == ENCHANTED ? 0xe8c048 : 0xb8b8c8;
	}
	uint32_t itemColour(int kind, int index)
	{
		return kind == WEAPON ? 0xd08a50 : kind == ARMOR ? (index < ARMORS ? 0x7aa86a : 0xb080d0) : kind == GOLD ? 0xe0b030 : 0x6ab0b0;
	}

	Canvas::Canvas(const gba::Panel::Look& l) : look(l), s(l.w / 640.0f), p(banana::pal(l.light))
	{
		const char* t = getenv("KIWAMI_ARIA_TRACE");
		trace = t && *t == '1';
		// the fonts Settings has: the theme's own, a Glass theme's Inter, else the menu's
		const auto& f = rnds::themeFiles;
		if (glassLook.blur > 0 && (f.fontRegular.empty() || f.fontMedium.empty()))
		{
			regular = rnds::Font::load(look.assets + "/../banana/fonts/Inter-Regular.ttf");
			mediumFont = rnds::Font::load(look.assets + "/../banana/fonts/Inter-Medium.ttf");
			if (regular && mediumFont) return;
		}
		regular = rnds::Font::load(f.fontRegular.empty() ? look.assets + "/fonts/PixelifySans-Regular.ttf" : f.fontRegular);
		mediumFont = rnds::Font::load(f.fontMedium.empty() ? look.assets + "/fonts/PixelifySans-Medium.ttf" : f.fontMedium);
	}

	// ---- a frame ---------------------------------------------------------------------------------------------------

	void Canvas::begin()
	{
		frame++;
		hits.clear();
		area = Drag();
		for (auto& l : lists) l.second.shown = false;
		if (trace) fprintf(stderr, "banana-ui: aria text: ----\n");
		box("screen", 0, 0, 640, 480);
	}

	void Canvas::end()
	{
		if (lit)
		{
			Color c = p.accent;
			c.a = 0.22f;
			fill(press.x, press.y, press.w, press.h, c);
		}
		// (a list's panes of glass are other ones each time it moves)
		for (auto i = glass.begin(); i != glass.end();) i = i->second.used + 2 < frame ? glass.erase(i) : std::next(i);
		if (cache.size() > 2000)
			for (auto i = cache.begin(); i != cache.end();)
			{
				if (i->second.used + 2 < frame) { wrapped.erase(i->first); i = cache.erase(i); }
				else ++i;
			}
	}

	// ---- drawing ---------------------------------------------------------------------------------------------------

	Color Canvas::track() const { return light() ? rnds::mix(p.line, 0.45f, p.screenBand) : rnds::mix(p.line, 0.28f, p.screenBg); }

	void Canvas::put(const Cached& c, float x, float y, const Color& tint)
	{
		if (c.tex) look.be->draw(c.tex, x - c.ox, y - c.oy, (float)c.tex->w, (float)c.tex->h, tint);
	}

	void Canvas::fill(float x, float y, float w, float h, const Color& c)
	{
		if (!visible(y, h) || w <= 0 || h <= 0) return;
		const float x0 = std::round(X(x)), y0 = std::round(X(y));
		look.be->fill(x0, y0, std::max(1.0f, std::round(X(x + w)) - x0), std::max(1.0f, std::round(X(y + h)) - y0), c);
	}

	// a Glass theme's box: the screen its picture, a panel frosted glass with the theme's tint and edge, what is picked
	// the accent, flat. False: a kind that keeps its own look
	bool Canvas::glassBox(const std::string& kind, float x, float y, float w, float h)
	{
		const bool pill = glassLook.pills && (kind == "dock" || kind == "tab" || kind == "back");
		const bool plate = kind == "pick" || kind == "tab" || kind == "back";
		const float radius = (pill && kind == "dock") ? h / 2 : (kind == "bubble" || kind == "dock" ? 12 : kind == "hero" ? 14 : kind == "slot" ? 10 : 0) * glassLook.round;
		const float dx = std::round(X(x)), dy = std::round(X(y));
		const int dw = (int)std::lround(X(w)), dh = (int)std::lround(X(h));
		if (kind == "screen")
		{
			auto i = cache.find("wall");
			if (i == cache.end())
			{
				Cached c;
				if (auto wall = glassBackdrop(look.screen, look.w, look.h, 0)) c.tex = look.be->upload(*wall, false);
				i = cache.emplace("wall", c).first;
			}
			i->second.used = frame;
			if (i->second.tex) put(i->second, 0, 0, Color(1, 1, 1, 1));
			else look.be->fill(0, 0, (float)look.w, (float)look.h, p.screenBg);
			return true;
		}
		if ((!plate && radius <= 0) || dw <= 0 || dh <= 0) return false;
		const std::string size = std::to_string(dw) + "x" + std::to_string(dh);
		if (radius > 0 && glassLook.shadow >> 24)
		{
			auto i = cache.find("shadow:" + size + ":" + kind);
			if (i == cache.end())
			{
				int pad = 0;
				const rnds::Bitmap b = softShadow(dw, dh, X(radius), X(10), pad);
				Cached c;
				if (!b.empty()) c.tex = look.be->upload(b, true);
				c.ox = c.oy = pad;
				i = cache.emplace("shadow:" + size + ":" + kind, c).first;
			}
			i->second.used = frame;
			put(i->second, dx, dy + std::round(X(3)), argb(glassLook.shadow));
		}
		if (radius > 0)
		{
			const std::string key = std::to_string((int)dx) + "," + std::to_string((int)dy) + ":" + size + ":" + kind;
			auto i = glass.find(key);
			if (i == glass.end())
			{
				const float rad[4] = { X(radius), X(radius), X(radius), X(radius) };
				Cached c;
				if (auto bd = glassBackdrop(look.screen, look.w, look.h, (int)std::lround(X(glassLook.blur))))
				{
					const rnds::Bitmap b = glassPiece(*bd, (int)dx, (int)dy, dw, dh, rad);
					if (!b.empty()) c.tex = look.be->upload(b, false);
				}
				i = glass.emplace(key, c).first;
			}
			i->second.used = frame;
			put(i->second, dx, dy, Color(1, 1, 1, 1));
		}
		auto i = cache.find("pane:" + kind + ":" + size);
		if (i == cache.end())
		{
			rnds::BoxStyle st;
			if (plate) { st.radius = pill ? dh / 2.0f : X((kind == "back" ? 14 : 10) * glassLook.round); st.bg = p.pick; }
			else
			{
				st.radius = X(radius); st.bg = argb(glassLook.pane);
				st.border = glassLook.shadow >> 24 ? 0.0f : std::max(1.0f, std::round(s));
				st.borderColor = argb(glassLook.edge);
			}
			const rnds::PaintedBox b = rnds::paintBox(st, dw, dh);
			Cached c;
			c.tex = look.be->upload(b.bmp, true);
			c.ox = b.originX; c.oy = b.originY;
			i = cache.emplace("pane:" + kind + ":" + size, c).first;
		}
		i->second.used = frame;
		put(i->second, dx, dy, Color(1, 1, 1, 1));
		return true;
	}

	void Canvas::box(const std::string& kind, float x, float y, float w, float h, uint32_t tint)
	{
		if (!visible(y - 6, h + 12)) return;
		if (glassLook.blur > 0 && glassBox(kind, x, y, w, h)) return;
		if (kind == "dock") { box("bubble", x, y, w, h); return; }
		if (kind == "tab") { box("pick", x, y, w, h); return; }
		const int dw = (int)std::lround(X(w)), dh = (int)std::lround(X(h));
		const std::string key = "box:" + kind + ":" + std::to_string(tint) + ":" + std::to_string(dw) + "x" + std::to_string(dh);
		auto i = cache.find(key);
		if (i == cache.end())
		{
			rnds::BoxStyle st;
			const auto inset = [&](float dy, float spread, const Color& c) { return rnds::Shadow{ 0, X(dy), X(spread), c, true }; };
			const auto outer = [&](float d, const Color& c) { return rnds::Shadow{ X(d), X(d), 0, c, false }; };
			const auto bands = [&](float at, const Color& top, const Color& body) { st.bg = body; st.bands = { rnds::Band{ 0, X(at), top }, rnds::Band{ X(at), -1, body } }; };
			const float b3 = s == 1 ? 3 : std::max(1.0f, std::floor(3 * s)), b2 = std::max(1.0f, std::round(2 * s));
			st.ditherScale = s; st.ditherA = p.ditherA; st.ditherB = p.ditherB;
			if (kind == "screen")
			{
				st.radius = X(2); st.bg = p.screenBg; st.dither = rnds::themeFiles.dither;
				st.shadows = { inset(0, 4, p.screenFrame), inset(8, 0, p.screenBand) };
			}
			else if (kind == "bubble")
			{
				st.radius = X(12); st.border = b3; st.borderColor = p.line;
				bands(10, p.bubbleBand, p.bubbleBody);
				st.shadows = { inset(-6, 0, p.bubbleLow), outer(4, p.blackish) };
			}
			else if (kind == "hero")
			{
				st.radius = X(14); st.border = b3; st.borderColor = p.edge;
				bands(10, p.panelBand, p.panelBody);
				st.shadows = { inset(-6, 0, p.panelLow), outer(4, p.shade45) };
			}
			else if (kind == "slot")
			{
				st.radius = X(10); st.border = b2; st.borderColor = p.line;
				bands(6, p.panelBand, p.panelBody);
				st.shadows = { inset(-4, 0, p.panelLow) };
			}
			else if (kind == "pick")
			{
				st.radius = X(10); st.border = b2; st.borderColor = p.pickEdge;
				bands(6, p.pickBand, p.pick);
				st.shadows = { inset(-4, 0, p.pickLow), outer(2, p.shade45) };
			}
			else if (kind == "back")
			{
				st.radius = X(14); st.border = b3; st.borderColor = p.pickEdge;
				bands(10, p.pickBand, p.pick);
				st.shadows = { inset(-6, 0, p.pickLow), outer(4, p.shade45) };
			}
			else if (kind == "chip")
			{
				st.radius = X(5); st.bg = Color::hex(tint);
				st.shadows = { inset(-2, 0, Color(0, 0, 0, 0.22f)) };
			}
			const rnds::PaintedBox b = rnds::paintBox(st, dw, dh);
			Cached c;
			c.tex = look.be->upload(b.bmp, true);
			c.ox = b.originX; c.oy = b.originY;
			i = cache.emplace(key, c).first;
		}
		i->second.used = frame;
		put(i->second, std::round(X(x)), std::round(X(y)), Color(1, 1, 1, 1));
	}

	rnds::TextLine Canvas::layout(const std::string& t, const rnds::TextStyle& st, bool raw, float maxW) const
	{
		const rnds::Translator was = rnds::translator();
		if (raw) rnds::setTranslator(nullptr);
		rnds::TextLine l = maxW > 0 ? rnds::layoutEllipsis(rnds::utf8to32(t), st, (int)maxW) : rnds::layoutLine(rnds::utf8to32(t), st);
		rnds::setTranslator(was);
		return l;
	}

	Canvas::Cached& Canvas::line(const std::string& t, bool medium, float size, bool raw, float maxW, bool draw)
	{
		const int fit = maxW > 0 ? std::max(1, (int)maxW) : 0;
		const std::string key = std::string(medium ? "m" : "r") + (raw ? "=" : "~") + std::to_string((int)std::lround(size * 4)) + "," + std::to_string(fit) + ":" + t;
		auto i = cache.find(key);
		const bool made = i == cache.end();
		if (made) i = cache.emplace(key, Cached()).first;
		Cached& c = i->second;
		c.used = frame;
		if (made || (draw && !c.drawn))
		{
			rnds::TextStyle st;
			st.font = medium ? mediumFont : regular;
			st.size = size;
			if (!st.font) return c;
			const rnds::TextLine l = layout(t, st, raw, (float)fit);
			c.w = l.width;
			if (draw)
			{
				const rnds::TextBitmap b = rnds::renderLine(l, st, s, st.font->ascent(size));
				if (!b.bmp.empty()) c.tex = look.be->upload(b.bmp, true);
				c.ox = b.padX; c.oy = b.padY;
				c.drawn = true;
			}
		}
		return c;
	}

	float Canvas::text(const std::string& t, bool medium, float size, float x, float top, const Color& c, bool raw, float maxW)
	{
		if (t.empty()) return 0;
		const bool shown = visible(top - 4, size * 1.6f + 8);
		const Cached& l = line(t, medium, size, raw, maxW, shown);
		if (!shown) return l.w;
		if (trace) fprintf(stderr, "banana-ui: aria text: %s\n", t.c_str());
		put(l, std::floor(X(x)), std::floor(X(top)), c);
		return l.w;
	}
	float Canvas::measure(const std::string& t, bool medium, float size, bool raw)
	{
		return t.empty() ? 0 : line(t, medium, size, raw, 0, false).w;
	}
	float Canvas::fitting(const std::string& t, bool medium, float size, float width, bool raw)
	{
		while (size > 11 && measure(t, medium, size, raw) > width) size--;
		return size;
	}
	float Canvas::textR(const std::string& t, bool medium, float size, float right, float top, const Color& c, bool raw, float maxW)
	{
		float w = measure(t, medium, size, raw);
		if (maxW > 0) w = std::min(w, maxW);
		text(t, medium, size, right - w, top, c, raw, maxW);
		return w;
	}
	float Canvas::textC(const std::string& t, bool medium, float size, float middle, float top, const Color& c, bool raw, float maxW)
	{
		float w = measure(t, medium, size, raw);
		if (maxW > 0) w = std::min(w, maxW);
		text(t, medium, size, middle - w / 2, top, c, raw, maxW);
		return w;
	}

	float Canvas::wrap(const std::string& t, float size, float x, float top, float width, int maxLines, const Color& c, bool raw)
	{
		if (t.empty() || !regular) return 0;
		const std::string key = "wrap" + std::string(raw ? "=" : "~") + std::to_string((int)std::lround(size * 4)) + "," + std::to_string((int)width) + "," + std::to_string(maxLines) + ":" + t;
		auto i = cache.find(key);
		if (i == cache.end())
		{
			rnds::TextStyle st;
			st.font = regular;
			st.size = size;
			const rnds::Translator was = rnds::translator();
			if (raw) rnds::setTranslator(nullptr);
			std::vector<std::string>& ls = wrapped[key];
			ls.clear();
			for (const rnds::TextLine& l : rnds::layoutWrap(rnds::utf8to32(t), st, (int)width, maxLines)) ls.push_back(utf8(l.text));
			rnds::setTranslator(was);
			i = cache.emplace(key, Cached()).first;
		}
		i->second.used = frame;
		const std::vector<std::string>& ls = wrapped[key];
		const float h = std::round(size * 1.45f);
		for (size_t n = 0; n < ls.size(); n++) text(ls[n], false, size, x, top + (float)n * h, c, true);	// (translated already)
		return (float)ls.size() * h;
	}

	float Canvas::chip(const std::string& label, uint32_t rgb, float x, float y, bool raw)
	{
		const float w = std::round(measure(label, true, 12, raw) + 14);
		box("chip", x, y, w, 18, rgb);
		text(label, true, 12, x + 7, y + 1.5f, Color::hex(rnds::inkOn(rgb)), raw);
		return w;
	}

	void Canvas::bar(float x, float y, float w, float h, float part, const Color& c)
	{
		fill(x, y, w, h, track());
		part = std::clamp(part, 0.0f, 1.0f);
		if (part > 0) fill(x, y, std::max(1.0f / s, w * part), h, c);
	}
	void Canvas::blocks(float x, float y, float w, float h, float part, const Color& c)
	{
		const int n = std::max(4, (int)(w / 11));
		const float bw = (w - (float)(n - 1) * 2) / (float)n;
		const int on = part > 0 ? std::max(1, (int)std::lround(std::min(part, 1.0f) * (float)n)) : 0;
		for (int i = 0; i < n; i++) fill(x + (float)i * (bw + 2), y, bw, h, i < on ? c : track());
	}
	void Canvas::button(const std::string& label, bool picked, float x, float y, float w, float h, std::function<void()> act)
	{
		box(picked ? "pick" : "slot", x, y, w, h);
		// (a theme's own font can be wider: a little smaller before it is cut)
		const float size = fitting(label, true, 14, w - 12);
		textC(label, true, size, x + w / 2, y + h / 2 - size * 0.65f, picked ? p.onPick : p.ink, false, w - 12);
		if (act) hit(x, y, w, h, std::move(act));
	}

	// ---- touch -----------------------------------------------------------------------------------------------------

	void Canvas::hit(float x, float y, float w, float h, std::function<void()> act, bool lights)
	{
		// (within what shows of the list being drawn)
		const float y0 = std::max(y, clipY0), y1 = std::min(y + h, clipY1);
		if (y1 > y0) hits.push_back({ x, y0, w, y1 - y0, std::move(act), lights });
	}

	float Canvas::beginList(int id, float x, float y, float w, float h, float content)
	{
		List& l = lists[id];
		l.vx = x; l.vy = y; l.vw = w; l.vh = h; l.shown = true;
		l.max = std::max(0.0f, content - h);
		l.y = std::clamp(l.y, 0.0f, l.max);		// (it can have got shorter)
		const float x0 = std::round(X(x)), y0 = std::round(X(y));
		look.be->pushClip(x0, y0, std::round(X(x + w)) - x0, std::round(X(y + h)) - y0);
		clipY0 = y; clipY1 = y + h;
		return y - l.y;
	}
	void Canvas::endList(int id)
	{
		List& l = lists[id];
		look.be->popClip();
		clipY0 = 0; clipY1 = 480;
		if (l.max <= 0) return;
		const float x = l.vx + l.vw - 4, h = std::max(24.0f, l.vh * l.vh / (l.vh + l.max));
		fill(x, l.vy, 4, l.vh, track());
		fill(x, l.vy + (l.vh - h) * (l.y / l.max), 4, h, p.accent);
	}
	void Canvas::drag(float x, float y, float w, float h, std::function<void(float, float)> moved) { area = { x, y, w, h, std::move(moved) }; }

	bool Canvas::touchDown(int px, int py, double now)
	{
		const float x = (float)px / s, y = (float)py / s;
		down = true;
		dragging = lit = false;
		downX = lastX = x; downY = lastY = y;
		listDown = -1;
		trail.assign(1, { now, y });
		const auto in = [&](float ax, float ay, float w, float h) { return x >= ax && x < ax + w && y >= ay && y < ay + h; };
		for (auto& l : lists)
			if (l.second.shown && in(l.second.vx, l.second.vy, l.second.vw, l.second.vh)) listDown = l.first, startList = l.second.y;
		onArea = area.moved && in(area.x, area.y, area.w, area.h);
		// (a press on a list still flung fast only stops it)
		stopTap = flung >= 0 && flung == listDown && std::fabs(speed) > FLING_TAP;
		stopFling();
		if (stopTap) return true;
		for (size_t i = hits.size(); i-- > 0;)
			if (in(hits[i].x, hits[i].y, hits[i].w, hits[i].h)) { press = hits[i]; return lit = hits[i].lights; }
		return false;
	}

	bool Canvas::touchMove(int px, int py, double now)
	{
		if (!down) return false;
		const float x = (float)px / s, y = (float)py / s;
		trail.push_back({ now, y });
		while (trail.size() > 2 && now - trail.front().first > 100) trail.erase(trail.begin());
		const bool was = lit;
		if (!dragging && (std::fabs(y - downY) > SLOP || (std::fabs(x - downX) > SLOP && listDown < 0))) dragging = true, lit = false;
		if (!dragging) return false;
		if (onArea && area.moved)
		{
			const float dx = x - lastX, dy = y - lastY;
			lastX = x; lastY = y;
			area.moved(dx, dy);
			return true;
		}
		if (listDown < 0) return was != lit;
		List& l = lists[listDown];
		const float to = std::clamp(startList - (y - downY), 0.0f, l.max);
		if (to == l.y) return was != lit;
		l.y = to;
		return true;
	}

	bool Canvas::touchUp(int px, int py, double now)
	{
		if (!down) return false;
		const float x = (float)px / s, y = (float)py / s;
		const bool was = lit;
		down = lit = false;
		if (dragging)
		{
			dragging = false;
			// let go while moving: the list goes on at the finger's speed
			const double t = trail.back().first - trail.front().first;
			const float v = listDown >= 0 && t >= 8 && now - trail.back().first < 60 ? -(trail.back().second - trail.front().second) / (float)t : 0;
			if (std::fabs(v) >= FLING_MIN) flung = listDown, speed = v, flungAt = -1;
			return was;
		}
		if (stopTap) { stopTap = false; return true; }
		// the last drawn is on top; a tap counts where it began and ended on the same thing
		for (size_t i = hits.size(); i-- > 0;)
		{
			const Hit& h = hits[i];
			const auto in = [&](float ax, float ay) { return ax >= h.x && ax < h.x + h.w && ay >= h.y && ay < h.y + h.h; };
			if (!in(x, y) || !in(downX, downY)) continue;
			upX = x; upY = y;
			const auto act = h.act;		// (it may draw anew, and the areas with it)
			act();
			return true;
		}
		return was;
	}

	bool Canvas::update(double now)
	{
		if (flung < 0) return false;
		const auto i = lists.find(flung);
		if (i == lists.end() || !i->second.shown) { stopFling(); return false; }
		if (flungAt < 0) { flungAt = now; return true; }
		List& l = i->second;
		const double dt = std::clamp(now - flungAt, 0.0, 100.0);
		flungAt = now;
		const float left = (float)std::exp(-dt / FLING_TAU);
		const float to = std::clamp(l.y + speed * (float)FLING_TAU * (1 - left), 0.0f, l.max);
		speed *= left;
		const bool moved = to != l.y;
		l.y = to;
		if ((dt > 0 && !moved) || std::fabs(speed) < FLING_STOP || to <= 0 || to >= l.max) stopFling();
		return moved;
	}
}
