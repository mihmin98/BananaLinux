#include "panel.h"

namespace banana::kiwami::aria
{
	bool Panel::update(double now)
	{
		if (!host || host->ready() != 1) return false;
		bool changed = again;
		again = false;
		if (!pages)
		{
			pages = std::make_unique<Pages>(look);
			changed = true;
		}
		Data d;
		if (host->take(d) && pages->setData(d)) changed = true;
		if (pages->update(now)) changed = true;
		host->want(onPages && pages->wantsEnemies());
		return changed;
	}

	void Panel::touch(bool down, int x, int y, double now)
	{
		if (!pagesShown()) return;
		if (down ? pages->touchDown(x, y, now) : pages->touchUp(x, y, now)) again = true;
		if (pages->takeClose()) onPages = false;
	}
}
