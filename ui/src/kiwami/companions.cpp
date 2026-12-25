// banana-ui (kiwami): the fork's companions behind upstream's hooks (companions.h).
#include "companions.h"
#include "gbpk/game.h"

namespace banana::kiwami
{
	Companions::Companions() : gb(std::make_unique<gbpk::Game>()) {}
	Companions::~Companions() = default;

	void Companions::open(bool panel, const std::string& system, const std::string& rom, const std::string& settingsConf, bool taken,
		const char* outPath, int& outFd)
	{
		gb->open(panel, system, rom, settingsConf, taken, outPath, outFd);
	}

	void Companions::attach(int outFd, const std::string& data) { gb->attach(outFd, data); }
	bool Companions::active() const { return gb->active(); }
	std::string Companions::requests(double now) { return gb->requests(now); }
	bool Companions::feed(const char* d, size_t n) { return gb->feed(d, n); }
	void Companions::release(Settings& view, std::mutex& uiLock) { gb->release(view, uiLock); }
	void Companions::close() { gb->close(); }

	bool Companions::script(const std::string& op, std::istream& args, Settings& s, const std::string& out, double now)
	{
		return gbpk::Game::script(op, args, s, out, now);
	}

	// ---- Settings' gbaPanel ----------------------------------------------------------------------------------------

	namespace { gbpk::Host* handed = nullptr; }

	void PanelSwitch::pending(gbpk::Host* host) { handed = host; }

	void PanelSwitch::open(gba::Host* host, pkmn::Companion* comp, const gba::Panel::Look& look)
	{
		gba.open(host, comp, look);
		gb.close();
		// (a Game Boy game's, once: the next game's panel is the next game's)
		if (!gba.active() && handed) gb.open(handed, look);
		handed = nullptr;
	}
}
