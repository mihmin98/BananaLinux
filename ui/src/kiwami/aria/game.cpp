#include "game.h"
#include "romfile.h"
#include "../companions.h"
#include "../../settings.h"
#include <algorithm>
#include <cstdio>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

namespace banana::kiwami::aria
{
	void Game::open(bool panel, const std::string& system, const std::string& rom, const std::string& conf, const char* outPath, int& outFd)
	{
		close();
		if (!panel || system != "gba" || getConfValue(conf, "kiwami_aria_companion", "off") != "on" || !isAria(readHeader(rom))) return;
		if (outFd < 0)
		{
			// RetroArch's stdout, held open both ways as upstream holds it
			unlink(outPath);
			if (mkfifo(outPath, 0600) == 0) outFd = ::open(outPath, O_RDWR | O_NONBLOCK | O_CLOEXEC);
			if (outFd < 0) { fprintf(stderr, "banana-ui: aria companion: no pipe for RetroArch's replies\n"); return; }
		}
		fprintf(stderr, "banana-ui: aria companion: Castlevania: Aria of Sorrow\n");
		host = std::make_unique<Host>(rom, getConfValue(conf, "kiwami_aria_spoilers", "hidden") == "all" ? Spoilers::ALL : Spoilers::HIDDEN);
	}

	void Game::attach(int outFd)
	{
		if (host && outFd >= 0) PanelSwitch::pending(host.get());
	}

	void Game::release(Settings& view, std::mutex& uiLock)
	{
		if (!host) return;
		{
			std::lock_guard<std::mutex> l(uiLock);
			view.gbaRelease();
		}
		host.reset();
	}

	void Game::close()
	{
		if (host) PanelSwitch::pending((Host*)nullptr);
		host.reset();
	}

	// ---- the headless tests ----------------------------------------------------------------------------------------

	bool Game::script(const std::string& op, std::istream& args, Settings& s, double now)
	{
		static Game g;
		if (op == "ariapanel")
		{
			int screen = 1, none = ::open("/dev/null", O_RDONLY);
			std::string conf, rom;
			args >> screen >> conf;
			std::getline(args >> std::ws, rom);
			s.gbaRelease();
			g.close();
			g.open(true, "gba", rom, conf, "", none);
			g.attach(none);
			::close(none);
			s.gameOpen("Castlevania - Aria of Sorrow", "Game Boy Advance", screen, true);
			s.gbaAttach(nullptr);
			fprintf(stderr, "banana-ui: ariapanel: companion %s\n", g.host ? "opened" : "none");
			return true;
		}
		if (op == "ariahost")
		{
			for (int i = 0; g.host && !g.host->ready() && i < 1000; i++) usleep(10000);
			s.gameUpdate(now);
			fprintf(stderr, "banana-ui: ariahost: %d view %s\n", g.host ? g.host->ready() : 0, s.gamePanelView().c_str());
			return true;
		}
		if (op == "ariafeed")
		{
			std::string file;
			std::getline(args >> std::ws, file);
			std::ifstream in(file, std::ios::binary);
			const std::vector<uint8_t> ram((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
			const std::string asked = g.requests(now);
			std::istringstream lines(asked);
			std::string out;
			int reads = 0;
			for (std::string l; std::getline(lines, l); reads++)
			{
				unsigned at = 0;
				int n = 0;
				if (sscanf(l.c_str(), "READ_CORE_MEMORY %x %d", &at, &n) != 2) continue;
				char t[40];
				snprintf(t, sizeof t, "READ_CORE_MEMORY %x", at);
				out += t;
				if (at < RAM || at - RAM + (size_t)n > ram.size()) { out += " -1 no memory map defined\n"; continue; }
				for (int i = 0; i < n; i++) { snprintf(t, sizeof t, " %02x", ram[at - RAM + (size_t)i]); out += t; }
				out += "\n";
			}
			if (!out.empty()) g.feed(out.data(), out.size());
			const bool drawn = s.gameUpdate(now);
			fprintf(stderr, "banana-ui: ariafeed %s: asked %d, %s, view %s\n", file.substr(file.find_last_of('/') + 1).c_str(), reads,
				drawn ? "drawn" : "nothing new", s.gamePanelView().c_str());
			return true;
		}
		return false;
	}
}
