#pragma once
// banana-ui (kiwami): the Aria of Sorrow companion's memory reader. While the game plays it asks the emulator for the
// parts of the game's work RAM the companion needs, through READ_CORE_MEMORY (RetroArch's stdin, or BananaFront's shared
// memory: the game panel sends what requests() gives and feeds the replies back). A set of reads goes out every 250 ms,
// the next only once the last was answered, and again after 10 s without an answer. The enemies' slots, most of the
// bytes, are asked for only while someone wants them, with every other set.
#include <cstdint>
#include <string>
#include <vector>

namespace banana::kiwami::aria
{
	constexpr uint32_t RAM = 0x02000000;
	constexpr int SLOT_FIRST = 0x1B, SLOT_COUNT = 46;	// (where the rooms' enemies and objects live)
	constexpr uint32_t SLOTS_AT = RAM + 0x4E4, SLOT_STRIDE = 0x84;
	constexpr uint32_t CLOCK_AT = SLOTS_AT + (SLOT_FIRST - 1) * SLOT_STRIDE + 0x14;	// Boss Rush's clock, in the slot before them
	constexpr int SLOT_READ = 0x48;				// (up to its place; the rest is drawing)

	// the last answered set's bytes, by the game's addresses
	struct Memory
	{
		struct Part { uint32_t addr = 0; std::vector<uint8_t> bytes; };
		std::vector<Part> parts;
		bool slots = false;			// the enemies' slots are among them
		// the byte at an address; null when n of them weren't read
		const uint8_t* at(uint32_t addr, uint32_t n) const;
		uint8_t u8(uint32_t a) const { const uint8_t* p = at(a, 1); return p ? *p : 0; }
		uint16_t u16(uint32_t a) const { const uint8_t* p = at(a, 2); return p ? (uint16_t)(p[0] | p[1] << 8) : 0; }
		uint32_t u32(uint32_t a) const { const uint8_t* p = at(a, 4); return p ? p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24 : 0; }
	};

	class Reader
	{
	public:
		void open();
		void close();
		bool active() const { return open_; }
		// the enemies' slots too, or no more: from the next set on
		void want(bool enemies) { want_ = enemies; }

		// the READ_CORE_MEMORY lines to send now ("" none)
		std::string requests(double nowMs);
		// the emulator's output, in whole lines or in pieces. What isn't a reply to one of its reads is skipped: another
		// companion's last ones may still come after it took over
		void feed(const char* data, size_t n);

		// counts the answered sets; memory() is the last one's
		uint64_t serial() const { return serial_; }
		const Memory& memory() const { return last_; }
		const std::string& error() const { return error_; }	// why the last set had no data ("" it had)

	private:
		struct Read { uint32_t addr = 0; int len = 0; bool done = false; std::vector<uint8_t> bytes; };
		std::vector<Read> set_;
		size_t waiting_ = 0;
		bool open_ = false, want_ = false, setSlots_ = false;
		double nextAt_ = 0, sentAt_ = 0, slotsAt_ = 0;
		std::string part_, error_, setError_;
		uint64_t serial_ = 0;
		Memory last_;
		void line(const std::string& l);
		void finish();
	};
}
