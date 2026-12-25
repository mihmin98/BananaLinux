#include "rules.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace banana::kiwami::aria
{
	namespace
	{
		constexpr int UNDINE = 0, SKULA = 1;
		constexpr int CHARGES[3] = { 17, 18, 19 };	// Devil, Manticore, Curly among the guardian souls

		int guardianOf(Needs n) { return (n >> 4) / 3; }
		int enchantedOf(Needs n) { return (n >> 4) % 3; }

		// the souls owned, as the needs count them
		struct Able
		{
			uint8_t abilities = 0;
			bool guardian[5] = { true }, enchanted[3] = { true };
			explicit Able(const State& s)
			{
				for (int i = 0; i < 4; i++) abilities |= (uint8_t)(s.owns(ABILITY, i + 1) << i);	// (0 is the backdash, which opens nothing)
				for (int i = 0; i < 3; i++) guardian[i + 1] = s.owns(GUARDIAN, i);
				guardian[4] = std::any_of(CHARGES, CHARGES + 3, [&](int c) { return s.owns(GUARDIAN, c); });
				enchanted[1] = s.owns(ENCHANTED, UNDINE), enchanted[2] = s.owns(ENCHANTED, SKULA);
			}
			bool can(Needs n) const { return !(n & 15 & ~abilities) && guardian[guardianOf(n)] && enchanted[enchantedOf(n)]; }
		};
	}

	uint8_t equipOf(Needs n)
	{
		const int g = guardianOf(n), e = enchantedOf(n);
		return (uint8_t)((g ? 1 << (g - 1) : 0) | (e ? EQUIP_UNDINE << (e - 1) : 0));
	}

	std::vector<int> equipSouls(uint8_t equip, const State& s)
	{
		std::vector<int> out;
		for (int i = 0; i < 3; i++) if (equip >> i & 1) out.push_back(Rom::soulIndex(GUARDIAN, i));
		if (equip & EQUIP_CHARGE)
		{
			const int* c = std::find_if(CHARGES, CHARGES + 3, [&](int n) { return s.owns(GUARDIAN, n); });
			out.push_back(Rom::soulIndex(GUARDIAN, c == CHARGES + 3 ? CHARGES[0] : *c));
		}
		if (equip & EQUIP_UNDINE) out.push_back(Rom::soulIndex(ENCHANTED, UNDINE));
		if (equip & EQUIP_SKULA) out.push_back(Rom::soulIndex(ENCHANTED, SKULA));
		return out;
	}

	std::shared_ptr<const Rules> Rules::load(const std::string& path, const std::string& sha1, const Rom& rom, std::string* why)
	{
		const auto no = [&](const std::string& what) { if (why) *why = what; return nullptr; };
		std::ifstream in(path);
		if (!in) return no("no " + path);
		auto r = std::make_shared<Rules>();
		const int rooms = (int)rom.rooms.size();
		r->gates.assign(rom.rooms.size(), {});
		r->items = rom.placed.size();
		std::vector<int> byFlag(256, -1);
		for (size_t i = 0; i < rom.placed.size(); i++)
			if (rom.placed[i].flag >= 0 && rom.placed[i].flag < 256) byFlag[(size_t)rom.placed[i].flag] = (int)i;
		bool format = false, ours = false;
		int line = 0;
		for (std::string l; std::getline(in, l);)
		{
			line++;
			const auto bad = [&](const char* what) { return no(path + ", line " + std::to_string(line) + ": " + what); };
			if (l.empty() || l[0] == '#') continue;
			std::istringstream s(l);
			std::string key;
			s >> key;
			if (key == "aria-rules") { int v = 0; s >> v; if (v != 1) return no(path + " is of another format"); format = true; }
			else if (!format) return no(path + " isn't the companion's rules");
			else if (key == "rom") { std::string v; s >> v; if (v != sha1) return no(path + " was made from another ROM"); ours = true; }
			else if (key == "gate")
			{
				int room = -1;
				Gate g;
				if (!(s >> room >> g.type >> g.value) || room < 0 || room >= rooms || !strchr("BADWF", g.type)) return bad("not a gate");
				if ((g.type == 'W' && (g.value < 0 || g.value >= WALLS)) || (g.type == 'F' && (g.value < 0 || g.value > 255)) || (g.type == 'A' && (g.value < 0 || g.value >= SOULS_OF[ABILITY])))
					return bad("not a gate");
				r->gates[(size_t)room] = g;
			}
			else if (key == "way")
			{
				int from = 0, exit = 0;
				Way w{ -1, (uint32_t)r->targets.size(), 0, -1, -1 };
				if (!(s >> from >> exit >> w.room) || w.room < 0 || w.room >= rooms || from < -1 || from >= rooms || exit < 0) return bad("not a way");
				// (a portal isn't on the map; its number comes after the exits')
				if (from >= 0 && exit < (int)rom.rooms[(size_t)from].exits.size())
				{
					const Room& f = rom.rooms[(size_t)from];
					const Exit& e = f.exits[(size_t)exit];
					const int x = f.mapX + e.cellX, y = f.mapY + e.cellY;
					const int fx = f.mapX + std::clamp<int>(e.cellX, 0, f.w - 1), fy = f.mapY + std::clamp<int>(e.cellY, 0, f.h - 1);
					if (x >= 0 && y >= 0 && x < MAP_W && y < CASTLE_H && fy < CASTLE_H && rom.cell(x, y).room == w.room) w.cellFrom = fy * MAP_W + fx, w.cellTo = y * MAP_W + x;
				}
				for (std::string t; s >> t;)
				{
					size_t i = 0;
					Target g{ 0, t[0] == '+', 0, (uint32_t)r->needs.size(), 0 };
					if (g.open) i++;
					if (i >= t.size()) return bad("not a target");
					g.type = t[i++];
					size_t end = std::min(t.find(':', i), t.size());
					g.to = atoi(t.substr(i, end - i).c_str());
					if (g.type == 'i') { g.to = g.to >= 0 && g.to < 256 ? byFlag[(size_t)g.to] : -1; if (g.to < 0) return bad("an item the ROM doesn't have"); }
					else if (g.type != 'w' && g.type != 'k') return bad("not a target");
					if (end == t.size()) r->needs.push_back(0);		// (nothing needed)
					else
					{
						if ((t.size() - end) % 2 == 0 || t.size() - end < 3 || t.find_first_not_of("0123456789abcdef", end + 1) != std::string::npos) return bad("not what a way needs");
						for (i = end + 1; i < t.size(); i += 2) r->needs.push_back((Needs)strtoul(t.substr(i, 2).c_str(), nullptr, 16));
						for (i = g.from; i < r->needs.size(); i++) if (r->needs[i] >> 4 > 14) return bad("not what a way needs");
					}
					g.count = (uint32_t)r->needs.size() - g.from;
					r->targets.push_back(g);
				}
				w.count = (uint32_t)r->targets.size() - w.from;
				r->ways.push_back(w);
			}
		}
		if (!ours || r->ways.empty()) return no(path + " is cut short");
		for (const Target& t : r->targets)
			if (t.type == 'w' && (t.to < 0 || t.to >= (int)r->ways.size())) return no(path + " is cut short");
		return r;
	}

	Reach Rules::reach(const State& s) const
	{
		Reach r;
		r.rooms.assign(gates.size(), 0), r.held.assign(gates.size(), 0);
		r.items.assign(items, {});
		const Able able(s);
		struct At { bool reached = false; uint8_t equip = 0; int wall = -1; };
		std::vector<At> at(ways.size());
		std::vector<At> key(gates.size());		// a gate's switch, and what getting to it takes
		std::vector<char> queued(ways.size(), 0);
		std::vector<int> queue;
		// an easier way to the same place counts instead: through no unbroken wall, then with less to equip
		const auto better = [](bool reached, int wall, uint8_t equip, int oldWall, uint8_t oldEquip)
		{
			if (!reached) return true;
			if ((wall < 0) != (oldWall < 0)) return wall < 0;
			return __builtin_popcount(equip) < __builtin_popcount(oldEquip);
		};
		const auto come = [&](int way, uint8_t equip, int wall)
		{
			At& a = at[(size_t)way];
			if (!better(a.reached, wall, equip, a.wall, a.equip)) return;
			a = { true, equip, wall };
			if (!queued[(size_t)way]) queued[(size_t)way] = 1, queue.push_back(way);
		};
		// from the start, and from wherever the player has gone from one room to the next
		const auto been = [&](int cell) { return cell >= 0 && s.seen(cell % MAP_W, cell / MAP_W); };
		come(0, 0, -1);
		for (size_t i = 1; i < ways.size(); i++)
			if (been(ways[i].cellFrom) && been(ways[i].cellTo)) come((int)i, 0, -1);
		while (!queue.empty())
		{
			const int i = queue.back();
			queue.pop_back(), queued[(size_t)i] = 0;
			const Way& w = ways[(size_t)i];
			const At a = at[(size_t)i];
			const Gate& g = gates[(size_t)w.room];
			r.rooms[(size_t)w.room] = 1;
			if (g.type == 'B' && !(s.bosses & g.value)) { r.held[(size_t)w.room] = 1, r.bosses |= (uint16_t)g.value; continue; }
			if (g.type == 'A' && !s.owns(ABILITY, g.value)) continue;
			const bool broken = g.type == 'W' && s.flags[(size_t)g.value];
			const bool open = g.type == 'W' || (g.type == 'D' && (s.bosses & g.value)) || (g.type == 'F' && (s.flags[(size_t)g.value] || key[(size_t)w.room].reached));
			const At by = g.type == 'F' && !s.flags[(size_t)g.value] ? key[(size_t)w.room] : At{};
			for (uint32_t k = w.from; k < w.from + w.count; k++)
			{
				const Target& t = targets[k];
				if (t.open && !open) continue;
				const uint8_t so = (uint8_t)(a.equip | (t.open ? by.equip : 0));
				int least = -1;
				for (uint32_t n = t.from; n < t.from + t.count; n++)
					if (able.can(needs[n]) && (least < 0 || __builtin_popcount(so | equipOf(needs[n])) < __builtin_popcount((unsigned)least))) least = so | equipOf(needs[n]);
				if (least < 0) continue;
				const int wall = a.wall >= 0 ? a.wall : t.open && g.type == 'W' && !broken ? g.value : t.open ? by.wall : -1;
				if (t.type == 'w') come(t.to, (uint8_t)least, wall);
				else if (t.type == 'i')
				{
					Reach::Got& o = r.items[(size_t)t.to];
					if (better(o.reached, wall, (uint8_t)least, o.wall, o.equip)) o = { true, (uint8_t)least, wall };
				}
				else if (At& o = key[(size_t)w.room]; better(o.reached, wall, (uint8_t)least, o.wall, o.equip))
				{
					// what the switch opens can now be walked to from every way in already come by
					o = { true, (uint8_t)least, wall };
					for (size_t v = 0; v < ways.size(); v++)
						if (ways[v].room == w.room && at[v].reached && !queued[v]) queued[v] = 1, queue.push_back((int)v);
				}
			}
		}
		return r;
	}

	namespace
	{
		// the enemy is in the room now: some come only once a boss is beaten or a flag is set, and a boss doesn't come back
		bool stays(int enemy, const Room& room, const State& s)
		{
			const auto& B = bosses();
			const auto boss = std::find_if(B.begin(), B.end(), [&](const Boss& b) { return b.enemy == enemy; });
			return std::any_of(room.entities.begin(), room.entities.end(), [&](const Entity& e)
			{
				if (e.kind == ENT_ENEMY) return e.id == enemy && !(boss != B.end() && e.p0 && (s.bosses >> boss->bit & 1));
				if (e.kind != ENT_OBJECT || e.p0 != enemy) return false;
				return (e.id == OBJ_BOSS_SPAWNER && e.p1 < 16 && (s.bosses >> e.p1 & 1)) || (e.id == OBJ_FLAG_SPAWNER && e.p1 < 256 && s.flags[e.p1]);
			});
		}
	}

	Now now(const Reach& r, const State& s, const Rom& rom)
	{
		Now n;
		const auto kind = [](const Placed& p)
		{
			if (p.isSoul) return p.kind == ABILITY ? 0 : (p.kind == GUARDIAN && p.index < 3) || (p.kind == ENCHANTED && p.index <= SKULA) ? 1 : 2;
			return p.kind == WEAPON || p.kind == ARMOR ? 3 : p.kind == CONSUMABLE ? 4 : 5;
		};
		for (size_t i = 0; i < rom.placed.size() && i < r.items.size(); i++)
		{
			const Placed& p = rom.placed[i];
			if (!r.items[i].reached || s.taken[(size_t)p.flag] || !s.there(p) || p.room < 0) continue;
			n.items.push_back({ (int)i, r.items[i].equip, r.items[i].wall });
			n.itemsIn[rom.rooms[(size_t)p.room].area]++;
		}
		// (Rom::placed goes by area and room, which stays the order within a kind)
		std::stable_sort(n.items.begin(), n.items.end(), [&](const Now::Item& a, const Now::Item& b) { return kind(rom.placed[(size_t)a.placed]) < kind(rom.placed[(size_t)b.placed]); });

		const int luck = s.stats[3];
		const bool ring = s.accessory == SOUL_EATER_RING;
		for (size_t i = 0; i < rom.souls.size(); i++)
		{
			if (s.souls[i]) continue;
			Now::Hunt h{ (int)i, -1, -1, {} };
			for (int e : rom.souls[i].enemies)
				for (int room : rom.enemies[(size_t)e].rooms)
				{
					if (!r.rooms[(size_t)room] || r.held[(size_t)room] || !stays(e, rom.rooms[(size_t)room], s)) continue;
					h.enemy = e, h.room = room;
					break;
				}
			if (h.enemy < 0) continue;
			h.odds = soulOdds(rom.enemies[(size_t)h.enemy], luck, false, ring, s.hard);
			n.souls.push_back(h);
			n.soulsIn[rom.rooms[(size_t)h.room].area]++;
		}
		std::stable_sort(n.souls.begin(), n.souls.end(), [](const Now::Hunt& a, const Now::Hunt& b) { return a.odds.hits * b.odds.range > b.odds.hits * a.odds.range; });

		for (const Boss& b : bosses())
			if (r.bosses >> b.bit & 1) n.bosses.push_back(b);
		return n;
	}

	bool nowChanged(const State& a, const State& b)
	{
		return a.souls != b.souls || a.flags != b.flags || a.taken != b.taken || a.bosses != b.bosses || a.visited != b.visited || a.hard != b.hard ||
			a.stats[3] != b.stats[3] || a.accessory != b.accessory;
	}
}
