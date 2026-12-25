#include "pages.h"
#include "../../lang.h"
#include <algorithm>

namespace banana::kiwami::aria
{
	const std::vector<Pages::Tab>& Pages::tabs(Mode m)
	{
		static const std::vector<Tab> CASTLE = { { Page::MAP, "Map", &Pages::map }, { Page::NOW, "Now", &Pages::now }, { Page::SOULS, "Souls", &Pages::souls },
				{ Page::ENEMIES, "Enemies", &Pages::enemies }, { Page::GEAR, "Gear", &Pages::gear }, { Page::PROGRESS, "Progress", &Pages::progress } },
			JULIUS = { { Page::MAP, "Map", &Pages::map }, { Page::ENEMIES, "Enemies", &Pages::enemies }, { Page::BOSSES, "Bosses", &Pages::bossesPage } },
			RUSH = { { Page::RUSH, "Fight", &Pages::rush } }, NONE;
		return m == Mode::WAITING ? NONE : m == Mode::BOSS_RUSH ? RUSH : m == Mode::JULIUS ? JULIUS : CASTLE;
	}

	std::string grouped(long long n)
	{
		std::string t = std::to_string(n);
		for (int i = (int)t.size() - 3; i > (n < 0 ? 1 : 0); i -= 3) t.insert((size_t)i, " ");
		return t;
	}

	bool Pages::looksSame(const State& a, const State& b) const
	{
		if (page == Page::NOW) return a.mode == b.mode && !nowChanged(a, b) && a.defeated == b.defeated && a.foes == b.foes;
		if (page == Page::ENEMIES)
			return a.mode == b.mode && a.hard == b.hard && a.bossFight == b.bossFight && a.defeated == b.defeated && a.bosses == b.bosses && a.dropped[0] == b.dropped[0] &&
				a.dropped[1] == b.dropped[1] && a.souls == b.souls && a.stats[3] == b.stats[3] && a.accessory == b.accessory &&
				// (who is there, as an enemy in front of the player is known; the HP that shows is followFoes')
				std::equal(a.foes.begin(), a.foes.end(), b.foes.begin(), b.foes.end(), [](const Foe& x, const Foe& y) { return x.enemy == y.enemy; });
		if (page == Page::RUSH) return a.frames == b.frames && a.bestFrames == b.bestFrames;
		if (page == Page::SOULS && (a.foes != b.foes)) return false;		// (an enemy in front of the player is known)
		State x = a, y = b;
		for (State* s : { &x, &y })
		{
			s->foes.clear();
			s->frames = 0;
			if (page != Page::MAP || roomOpen != a.room) s->x = s->y = 0;
			if (page != Page::MAP) s->room = s->cellX = s->cellY = 0;
			if (page == Page::GEAR || page == Page::SOULS) { s->visited.fill(0); s->bossFight = false; s->flags.reset(); }
			else { if (page != Page::MAP || a.mode != Mode::JULIUS) s->hp = s->mp = 0; s->exp = s->gold = 0; s->status = 0; }
		}
		return x == y;
	}

	bool Pages::setData(const Data& data)
	{
		const Data was = std::move(d);
		d = data;
		const auto mode = [](const Data& e) { return e.rom && e.state ? e.state->mode : Mode::WAITING; };
		const std::vector<Tab>& ts = tabs(mode(d));
		const auto has = [&](Page p) { return std::any_of(ts.begin(), ts.end(), [&](const Tab& t) { return t.page == p; }); };
		if (mode(d) != mode(was))
		{
			// another set of pages: its first one, unless the page shown is in it too
			if (!ts.empty() && !has(page)) show(ts[0].page);
		}
		const State* old = mode(was) != Mode::WAITING ? was.state.get() : nullptr;
		bool changed = mode(d) != mode(was);
		// (a fight of Boss Rush isn't one here: a castle's loaded during it starts its own)
		const bool fought = old && old->bossFight && old->mode != Mode::BOSS_RUSH;
		if (has(Page::ENEMIES) || beforeFight) changed |= followFight(fought, playing() && d.state->bossFight);
		if (!playing()) foe.reset();
		else if (followFoes(old, *d.state) && (page == Page::ENEMIES || page == Page::RUSH)) changed = true;
		if (playing())
		{
			// another save, where the room open or picked hasn't been visited
			if (roomOpen >= 0 && !canOpen(roomOpen)) roomOpen = -1;
			if (mapRoom >= 0 && !canOpen(mapRoom)) mapRoom = -1;
			// (known by its mode, or by a cell no longer visited: a game under way only adds to them.) The map begins anew
			bool other = mode(d) != mode(was);
			for (size_t y = 0; !other && y < old->visited.size(); y++) other = old->visited[y] & ~d.state->visited[y];
			if (other) { mapArea = -1; mapFollow = true; mapCentred = false; }
			// the area lit has nothing left: its row, which puts it out, is gone
			const auto left = [&](const Data& e) { return e.now ? e.now->itemsIn[(size_t)mapArea] + e.now->soulsIn[(size_t)mapArea] : 0; };
			if (mapArea >= 0 && left(was) && !left(d)) mapArea = -1;
		}
		if (changed) return true;
		if (mode(d) == Mode::WAITING) return d.noMemory != was.noMemory;
		return !looksSame(*was.state, *d.state);
	}

	void Pages::show(Page p)
	{
		page = p;
		roomOpen = nowArea = -1;
		enemyFollow = true;
		if (foe) { enemyPicked = foe->enemy; rowShown(enemyPicked); }
		beforeFight.reset();
	}

	std::string Pages::name() const
	{
		if (playing() && page == Page::MAP && roomOpen >= 0) return "Room";
		if (playing())
			for (const Tab& t : tabs(d.state->mode)) if (t.page == page) return t.name;
		return "Waiting";
	}

	void Pages::draw()
	{
		c.begin();
		if (!playing()) waiting();
		else
			for (const Tab& t : tabs(d.state->mode)) if (t.page == page) { (this->*t.draw)(); break; }
		dock();
		c.end();
	}

	void Pages::header(const std::string& title, const std::string& sub, bool rawTitle, float width)
	{
		c.text(title, true, 20, 16, 9, c.pal().ink, rawTitle, width);
		c.text(sub, false, 12, 16, 35, c.pal().muted, true, width);
	}

	void Pages::dock()
	{
		// Menu where the menu has the companion's icon: the same spot switches
		c.box("back", 512, 6, 116, 44);
		c.textC("Menu", true, 14, 570, 18, c.pal().onPick, false, 100);
		c.hit(500, 0, 140, 54, [this] { closing = true; });
		const std::vector<Tab>& ts = tabs(playing() ? d.state->mode : Mode::WAITING);
		if (ts.empty()) return;
		c.box("dock", 12, 424, 616, 48);
		const float w = 604.0f / (float)ts.size();
		for (size_t i = 0; i < ts.size(); i++)
		{
			const float x = 18 + (float)i * w;
			const bool on = ts[i].page == page;
			if (on) c.box("tab", x + 1, 430, w - 2, 36);
			c.textC(ts[i].name, true, 14, x + w / 2, 439, on ? c.pal().onPick : c.pal().ink, false, w - 8);
			c.hit(x, 424, w, 56, [this, p = ts[i].page] { show(p); });
		}
	}

	void Pages::waiting()
	{
		header("Aria of Sorrow", lang::tr("No game under way"));
		c.box("hero", 60, 110, 520, 190);
		if (d.noMemory)
		{
			c.text("No look at the game", true, 22, 88, 136, c.pal().ink, false, 464);
			c.wrap("The emulator doesn't let the companion read the game's memory. The game plays on as usual.", 14, 88, 178, 464, 4, c.pal().muted);
			return;
		}
		c.text("Waiting for your save", true, 22, 88, 136, c.pal().ink, false, 464);
		c.wrap("Start or load a game: your companion shows up once the castle is on the screen.", 14, 88, 178, 464, 4, c.pal().muted);
	}
}
