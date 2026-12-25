// banana-ui (kiwami): the Aria of Sorrow companion's Now: what can be got with the souls owned and the story so far, in
// the whole castle or one area of it. The bosses within reach first, as what lies behind them isn't listed; then what
// lies in the castle, upgrades first, and the souls missing from the enemies that can be reached, best odds first.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>

namespace banana::kiwami::aria
{
	std::string Pages::roomName(int room) const
	{
		const Room& r = d.rom->rooms[(size_t)room];
		return std::string(lang::tr(areaName(r.area))) + ", " + lang::tr("room") + " " + std::to_string(r.number);
	}

	// "1 in 15"
	std::string chance(const Odds& o)
	{
		if (o.hits <= 0) return "-";
		if (o.hits >= o.range) return lang::tr("always");
		return lang::tr("1 in") + std::string(" ") + std::to_string((o.range + o.hits / 2) / o.hits);
	}

	void Pages::openNow(int area) { show(Page::NOW); nowArea = area; }

	// a place on the map: the room where everything is shown, or it was come to anyway; else its area
	void Pages::showOnMap(int room, bool exact)
	{
		if (room < 0) return;
		const int area = d.rom->rooms[(size_t)room].area;
		show(Page::MAP);
		mapArea = area;
		mapRoom = exact && area != REALM ? room : -1;
		mapNear = mapNear && mapRoom >= 0;
		mapFollow = true; mapCentred = false;
	}

	void Pages::now()
	{
		const State& s = *d.state;
		const Rom& rom = *d.rom;
		const SPal& p = c.pal();
		const bool all = d.spoilers == Spoilers::ALL;
		const auto areaOf = [&](int room) { return (int)rom.rooms[(size_t)room].area; };
		const auto wanted = [&](int room) { return room >= 0 && (nowArea < 0 || areaOf(room) == nowArea); };

		std::vector<const Now::Item*> items;
		std::vector<const Now::Hunt*> souls;
		struct Near { Boss boss; int room; };
		std::vector<Near> bossesNear;
		if (d.now)
		{
			for (const Now::Item& i : d.now->items) if (wanted(rom.placed[(size_t)i.placed].room)) items.push_back(&i);
			for (const Now::Hunt& h : d.now->souls) if (wanted(h.room)) souls.push_back(&h);
			for (const Boss& b : d.now->bosses)
			{
				const std::vector<int>& in = rom.enemies[b.enemy].rooms;
				const int room = in.empty() ? -1 : in[0];
				if (nowArea < 0 || wanted(room)) bossesNear.push_back({ b, room });
			}
		}
		header(nowArea < 0 ? "What you can get now" : areaName(nowArea), !d.now ? "" : std::to_string(items.size()) + " " + lang::tr(items.size() == 1 ? "item and" : "items and") + " " +
			std::to_string(souls.size()) + " " + lang::tr(souls.size() == 1 ? "soul within reach" : "souls within reach"), false, nowArea < 0 ? 482 : 368);
		if (nowArea >= 0)
		{
			c.box("slot", 392, 10, 110, 36);
			c.textC("All areas", true, 14, 447, 19, p.ink, false, 100);
			c.hit(386, 0, 114, 54, [this] { openNow(-1); });
		}
		if (!d.now)
		{
			c.box("bubble", 12, 58, 616, 358);
			c.wrap("What can be reached isn't known: the rules for it couldn't be read.", 14, 32, 80, 570, 3, p.muted);
			return;
		}

		float top = 58;
		if (!bossesNear.empty())
		{
			const size_t n = std::min<size_t>(bossesNear.size(), 4);
			const float w = (616 - 6 * (float)(n - 1)) / (float)n;
			for (size_t i = 0; i < n; i++)
			{
				const Near& b = bossesNear[i];
				const float x = 12 + (float)i * (w + 6);
				c.box("slot", x, 58, w, 42);
				c.fill(x + 10, 70, 18, 18, c.bad());
				std::string name = bossLabel(b.boss, s, rom, d.spoilers);
				if (n == 1) name = std::string(lang::tr("A boss to beat:")) + " " + name;
				c.text(name, true, 14, x + 38, 62, p.ink, true, w - 46);
				const std::string where = b.room < 0 ? "" : all ? roomName(b.room) : lang::tr(areaName(areaOf(b.room)));
				c.text(c.measure(where, false, 12, true) <= w - 46 ? where : lang::tr(areaName(areaOf(b.room))), false, 12, x + 38, 80, p.muted, true, w - 46);
				c.hit(x, 58, w, 42, [this, b, all] { showOnMap(b.room, all); });
			}
			top = 106;
		}

		// what lies in the castle
		c.box("bubble", 12, top, 360, 416 - top);
		c.text("In the castle", true, 15, 26, top + 11, p.ink, false, 260);
		c.textR(std::to_string(items.size()), true, 15, 358, top + 11, c.accent(), true);
		if (items.empty())
			c.wrap(!bossesNear.empty() ? "Nothing before the boss is beaten." : nowArea < 0 ? "Nothing for now: go on with the story, or look for new rooms." : "Nothing here for now.", 14, 26, top + 42, 330, 4, p.muted);
		else
		{
			const int id = list(Page::NOW, 0);
			float y = c.beginList(id, 16, top + 34, 354, 376 - top, 40 * (float)items.size());
			for (const Now::Item* i : items)
			{
				const Placed& it = rom.placed[(size_t)i->placed];
				if (c.visible(y, 40))
				{
					c.box("slot", 18, y, 342, 37);
					c.fill(26, y + 9, 18, 18, Color::hex(it.isSoul ? soulColour(it.kind) : itemColour(it.kind, it.index)));
					// (a wall still to break is told only with everything shown)
					std::string with;
					for (int soul : equipSouls(i->equip, s)) with += (with.empty() ? "" : " + ") + rom.souls[(size_t)soul].name;
					const bool wall = i->wall >= 0 && wallShown(i->wall, s, d.spoilers);
					const float w = with.empty() ? 0 : c.textR(lang::tr("equip") + std::string(" ") + with, false, 12, 350, y + 4, c.accent(), true, 176);
					const float under = wall ? c.textR("breakable wall", false, 12, 350, y + 20, p.muted, false, 130) : 0;
					const std::string label = itemLabel(it, s, rom, d.spoilers);
					c.text(label, true, 14, 52, y + 3, p.ink, label != itemKind(it), 288 - w);		// (a kind is translated, a name isn't)
					c.text(all ? roomName(it.room) : lang::tr(areaName(areaOf(it.room))), false, 12, 52, y + 20, p.muted, true, 288 - under);
				}
				c.hit(18, y, 342, 40, [this, room = it.room, all] { showOnMap(room, all); });
				y += 40;
			}
			c.endList(id);
		}

		// the souls missing
		c.box("bubble", 380, top, 248, 416 - top);
		c.text("Souls", true, 15, 394, top + 11, p.ink, false, 160);
		c.textR(std::to_string(souls.size()), true, 15, 614, top + 11, c.accent(), true);
		const Item* ring = rom.item(ARMOR, SOUL_EATER_RING);
		const bool tip = !souls.empty() && ring && s.accessory != SOUL_EATER_RING;
		if (souls.empty()) c.wrap("None missing from the enemies within reach.", 14, 394, top + 42, 218, 4, p.muted);
		else
		{
			const int id = list(Page::NOW, 1);
			float y = c.beginList(id, 384, top + 34, 242, 376 - top - (tip ? 22 : 0), 46 * (float)souls.size());
			for (const Now::Hunt* h : souls)
			{
				if (c.visible(y, 46))
				{
					c.box("slot", 386, y, 230, 43);
					const float w = c.textR(chance(h->odds), true, 14, 606, y + 5, c.good(), true);
					c.text(soulLabel(h->soul, s, rom, d.spoilers), true, 14, 396, y + 5, p.ink, true, 200 - w);
					const std::string from = enemyLabel(h->enemy, s, rom, d.spoilers), area = lang::tr(areaName(areaOf(h->room)));
					c.text(from == UNKNOWN ? area : from + ", " + area, false, 12, 396, y + 24, p.muted, true, 210);
				}
				c.hit(386, y, 230, 46, [this, h = *h] { huntTapped(h); });
				y += 46;
			}
			c.endList(id);
		}
		if (tip) c.text(ring->name + " " + lang::tr("worn: more souls"), false, 12, 394, 393, p.muted, true, 224);
	}

	// where the enemy is; its room only when it isn't a surprise any more
	void Pages::huntTapped(const Now::Hunt& h) { showOnMap(h.room, d.spoilers == Spoilers::ALL || met(h.enemy, *d.state, *d.rom)); }
}
