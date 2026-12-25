// banana-ui (kiwami): the fork's companions behind upstream's hooks (companions.h, which says its licence).
// SPDX-License-Identifier: GPL-3.0-only
#include "companions.h"
#include "aria/game.h"
#include "aria/romfile.h"
#include "gbpk/game.h"

namespace banana::kiwami
{
	Companions::Companions() : gb(std::make_unique<gbpk::Game>()), ar(std::make_unique<aria::Game>()) {}
	Companions::~Companions() = default;

	void Companions::open(bool panel, const std::string& system, const std::string& rom, const std::string& settingsConf, bool taken,
		const char* outPath, int& outFd)
	{
		gb->open(panel, system, rom, settingsConf, taken, outPath, outFd);
		ar->open(panel, system, rom, settingsConf, outPath, outFd);
	}

	void Companions::attach(int outFd, const std::string& data) { gb->attach(outFd, data); ar->attach(outFd); }
	bool Companions::active() const { return gb->active() || ar->active(); }
	std::string Companions::requests(double now) { return gb->active() ? gb->requests(now) : ar->requests(now); }
	bool Companions::feed(const char* d, size_t n) { return gb->feed(d, n) || ar->feed(d, n); }
	void Companions::release(Settings& view, std::mutex& uiLock) { gb->release(view, uiLock); ar->release(view, uiLock); }
	void Companions::close() { gb->close(); ar->close(); }

	bool Companions::knowsAria(const std::string& rom) { return aria::isAria(aria::readHeader(rom)); }

	bool Companions::script(const std::string& op, std::istream& args, Settings& s, const std::string& out, double now)
	{
		return gbpk::Game::script(op, args, s, out, now) || aria::Game::script(op, args, s, now);
	}

	// ---- Settings' gbaPanel ----------------------------------------------------------------------------------------

	namespace { gbpk::Host* handed = nullptr; aria::Host* handedAria = nullptr; }

	void PanelSwitch::pending(gbpk::Host* host) { handed = host; }
	void PanelSwitch::pending(aria::Host* host) { handedAria = host; }

	void PanelSwitch::open(gba::Host* host, pkmn::Companion* comp, const gba::Panel::Look& look)
	{
		gba.open(host, comp, look);
		gb.close();
		ar.close();
		// (the game's own, once: the next game's panel is the next game's)
		if (!gba.active() && handed) gb.open(handed, look);
		if (!gba.active() && handedAria) ar.open(handedAria, look);
		handed = nullptr;
		handedAria = nullptr;
	}

	bool PanelSwitch::update(double now)
	{
		if (gba.active() || gb.active()) return with(*this, [&](auto& p) { return p.update(now); });
		// Aria of Sorrow's takes the panel here, once its ROM is confirmed: the game companion's pages are put aside, or
		// they would show in place of the menu
		const bool was = ar.active(), changed = ar.update(now);
		if (!was && ar.active()) generic = nullptr;
		return changed;
	}
}
