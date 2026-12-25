#include "host.h"
#include "romfile.h"
#include <cstdio>
#include <cstdlib>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace banana::kiwami::aria
{
	Host::Host(std::string romPath, Spoilers spoilers) : path(std::move(romPath))
	{
		newest.spoilers = spoilers;
		loader = std::thread([this] { load(); });
	}
	Host::~Host() { loader.join(); }

	void Host::load()
	{
		setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);	// (the game is starting meanwhile)
		auto bytes = std::make_shared<const std::vector<uint8_t>>(readRom(path));
		std::string sha1, why;
		if (bytes->empty())
		{
			fprintf(stderr, "banana-ui: aria companion: the game's file can't be read\n");
			status = -1;
			return;
		}
		if (!isUsa(*bytes, &sha1))
		{
			fprintf(stderr, "banana-ui: aria companion: not the USA release: %s\n", sha1.c_str());
			status = -2;
			return;
		}
		auto tables = Rom::load(bytes, &why);
		if (!tables)
		{
			fprintf(stderr, "banana-ui: aria companion: the game's tables can't be read: %s\n", why.c_str());
			status = -1;
			return;
		}
		const char* dir = getenv("KIWAMI_ARIA_DIR");	// (the tests')
		rules = Rules::load(std::string(dir && *dir ? dir : "/usr/share/banana/companions/aria") + "/rules.txt", sha1, *tables, &why);
		if (!rules) fprintf(stderr, "banana-ui: aria companion: no rules of what can be reached: %s\n", why.c_str());
		rom = tables;
		{
			std::lock_guard<std::mutex> l(m);
			newest.rom = tables;
			fresh = true;
		}
		fprintf(stderr, "banana-ui: aria companion: confirmed\n");
		status = 1;
	}

	std::string Host::requests(double now)
	{
		if (status != 1) return "";
		if (!reader.active()) reader.open();
		reader.want(wantEnemies);
		return reader.requests(now);
	}

	bool Host::feed(const char* data, size_t n)
	{
		if (status != 1) return false;
		if (!reader.active()) return true;		// (another companion's last replies)
		reader.feed(data, n);
		if (reader.serial() == serial) return true;
		serial = reader.serial();
		if (reader.error().empty()) took(reader.memory());
		else
		{
			std::lock_guard<std::mutex> l(m);
			if (!newest.noMemory) fprintf(stderr, "banana-ui: aria companion: no memory: %s\n", reader.error().c_str());
			fresh |= !newest.noMemory;
			newest.noMemory = true;
		}
		return true;
	}

	void Host::took(const Memory& mem)
	{
		auto s = std::make_shared<const State>(parse(mem, *rom));
		// (only this thread writes state, reach and now: read here without the lock)
		const std::shared_ptr<const State> was = newest.state;
		if (was && *was == *s && !newest.noMemory) return;
		std::shared_ptr<const Reach> reach = newest.reach;
		std::shared_ptr<const Now> now = newest.now;
		const bool castle = s->mode == Mode::CASTLE || s->mode == Mode::REALM;
		if (!castle || !rules) reach = nullptr, now = nullptr;
		else if (!now || !was || nowChanged(*was, *s))
		{
			reach = std::make_shared<const Reach>(rules->reach(*s));
			now = std::make_shared<const Now>(aria::now(*reach, *s, *rom));
		}
		if (now && s->room >= 0 && (!was || was->mode != s->mode || was->room != s->room))
		{
			const Room& r = rom->rooms[(size_t)s->room];
			fprintf(stderr, "banana-ui: aria companion: room %d/%d: %zu items, %zu souls, %zu bosses within reach\n", r.area, r.number,
				now->items.size(), now->souls.size(), now->bosses.size());
		}
		std::lock_guard<std::mutex> l(m);
		newest.state = s;
		newest.reach = reach;
		newest.now = now;
		newest.noMemory = false;
		fresh = true;
	}

	bool Host::take(Data& out)
	{
		std::lock_guard<std::mutex> l(m);
		if (!fresh) return false;
		out = newest;
		fresh = false;
		return true;
	}
}
