// banana-ui (kiwami): the Aria of Sorrow companion's memory reader (reader.h).
#include "reader.h"
#include "../../pokemon.h"
#include <cstdio>
#include <utility>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr double SET_MS = 250, SLOTS_MS = 500, AGAIN_MS = 10000;
		constexpr size_t LONGEST_LINE = 64 * 1024;
		// what every set reads (the addresses: state.cpp says what is at each)
		constexpr struct { uint32_t addr; int len; } BASE[] = {
			{ RAM + 0x10, 4 },			// the game's mode
			{ RAM + 0x64, 4 },			// what it does in the game: plays, pauses, changes rooms
			{ RAM + 0x9C, 0x2E4 },		// the slot's header, the map's visited cells, flags, items taken, warps, bosses
			{ RAM + 0x42C, 4 },			// a boss fight on
			{ RAM + 0x4CC, 4 },			// Boss Rush
			{ RAM + 0xA098, 8 },		// the camera
			{ RAM + 0x131EE, 0x1E2 },	// the player: current stats, place, equipment, inventories, souls, bestiary
		};
	}

	const uint8_t* Memory::at(uint32_t addr, uint32_t n) const
	{
		for (const Part& p : parts)
			if (addr >= p.addr && (uint64_t)(addr - p.addr) + n <= p.bytes.size()) return &p.bytes[addr - p.addr];
		return nullptr;
	}

	void Reader::open()
	{
		close();
		open_ = true;
	}

	void Reader::close() { *this = Reader(); }

	std::string Reader::requests(double nowMs)
	{
		if (!open_ || nowMs < nextAt_) return "";
		if (waiting_ && nowMs - sentAt_ < AGAIN_MS) return "";
		set_.clear();
		setError_.clear();
		part_.clear();
		for (const auto& b : BASE) set_.push_back({ b.addr, b.len, false, {} });
		setSlots_ = want_ && nowMs >= slotsAt_;
		if (setSlots_)
		{
			slotsAt_ = nowMs + SLOTS_MS;
			set_.push_back({ CLOCK_AT, 4, false, {} });
			for (uint32_t i = 0; i < (uint32_t)SLOT_COUNT; i++) set_.push_back({ SLOTS_AT + (SLOT_FIRST + i) * SLOT_STRIDE, SLOT_READ, false, {} });
		}
		waiting_ = set_.size();
		sentAt_ = nowMs;
		nextAt_ = nowMs + SET_MS;
		std::string out;
		char b[64];
		for (const Read& r : set_) { snprintf(b, sizeof b, "READ_CORE_MEMORY %x %d\n", r.addr, r.len); out += b; }
		return out;
	}

	void Reader::feed(const char* data, size_t n)
	{
		if (!open_) return;
		part_.append(data, n);
		size_t from = 0;
		for (size_t end; (end = part_.find('\n', from)) != std::string::npos; from = end + 1) line(part_.substr(from, end - from));
		part_.erase(0, from);
		if (part_.size() > LONGEST_LINE) part_.clear();
	}

	void Reader::line(const std::string& l)
	{
		uint32_t addr = 0;
		std::vector<uint8_t> bytes;
		if (!waiting_ || !pkmn::parseReply(l, addr, bytes)) return;
		for (Read& r : set_)
		{
			if (r.done || r.addr != addr || (!bytes.empty() && (int)bytes.size() != r.len)) continue;
			if (bytes.empty() && setError_.empty()) setError_ = "no data: " + l.substr(0, 80);
			r.bytes = std::move(bytes);
			r.done = true;
			if (!--waiting_) finish();
			return;
		}
	}

	void Reader::finish()
	{
		error_ = setError_;
		Memory m;
		if (error_.empty())
		{
			m.slots = setSlots_;
			for (Read& r : set_) m.parts.push_back({ r.addr, std::move(r.bytes) });
			// a set without the slots keeps the last ones read, while they are wanted
			if (!m.slots && want_ && last_.slots)
			{
				m.slots = true;
				for (Memory::Part& p : last_.parts)
					if (p.addr >= CLOCK_AT && p.addr < SLOTS_AT + (SLOT_FIRST + SLOT_COUNT) * SLOT_STRIDE) m.parts.push_back(std::move(p));
			}
		}
		last_ = std::move(m);
		serial_++;
	}
}
