// banana-ui (kiwami): the Aria of Sorrow companion's pages of the other modes. Julius collects nothing, so he has the
// map with his own HP and MP on it, the enemies and the bosses; Boss Rush is one page: who is fought, the time so far
// and the best one.
#include "pages.h"
#include "../../lang.h"
#include <algorithm>
#include <cstdio>

namespace banana::kiwami::aria
{
	// as the game writes it on its result: hundredths of 60 frames
	std::string clockOf(uint32_t frames)
	{
		char b[32];
		snprintf(b, sizeof b, "%u:%02u.%02u", frames / 3600, frames / 60 % 60, frames % 60 * 100 / 60);
		return b;
	}

	// under the map's room: the player himself, and what makes him stronger
	void Pages::juliusPanel()
	{
		const State& s = *d.state;
		const SPal& p = c.pal();
		c.box("hero", 438, 198, 190, 132);
		c.text("Julius", true, 16, 450, 208, p.ink, false, 166);
		const auto bar = [&](const char* what, int now, int most, float y, const Color& colour)
		{
			c.text(what, false, 13, 450, y, p.muted, false, 24);
			c.bar(478, y + 4, 78, 10, most > 0 ? (float)now / (float)most : 0, colour);
			c.textR(std::to_string(now), true, 13, 616, y, p.ink, true, 54);
		};
		bar("HP", s.hp, s.maxHp, 236, s.hp * 5 < s.maxHp ? c.bad() : c.good());
		bar("MP", s.mp, s.maxMp, 257, Color::hex(0x58a8f8));
		c.wrap("Each boss beaten makes him stronger.", 12, 450, 284, 166, 2, p.muted);
	}

	void Pages::bossesPage()
	{
		header("Bosses", lang::tr(d.state->hard ? "Hard game" : "Normal game"));
		bossList(12, 58, 616, 358);
	}

	void Pages::rush()
	{
		const State& s = *d.state;
		const SPal& p = c.pal();
		header("Boss Rush", s.bestFrames ? std::string(lang::tr("Best time")) + " " + clockOf(s.bestFrames) : lang::tr("No best time yet"));
		c.box("hero", 12, 58, 616, 358);
		c.text("Time", false, 14, 36, 76, p.muted, false, 200);
		c.text(clockOf(s.frames), true, 34, 36, 94, p.ink, true, 300);
		if (!foe)
		{
			c.text("No fight right now", true, 22, 36, 176, p.ink, false, 568);
			c.wrap("The time stands still until the next one starts.", 14, 36, 212, 568, 2, p.muted);
			return;
		}
		const Enemy& e = d.rom->enemies[(size_t)foe->enemy];
		c.text(e.name, true, c.fitting(e.name, true, 24, 568, true), 36, 170, p.ink, true, 568);
		foeHp(36, 208, 568, 16);
		float y = attributes("Weak to", e.weak, 36, 262, 604);
		attributes("Resists", e.resist, 36, y + 6, 604);
	}
}
