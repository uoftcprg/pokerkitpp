#include <pokerkit/lookup.h>

#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <deque>
#include <generator>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

namespace pokerkit {
	void Lookup::put(Key key, Value value) {
		if (2 * (size + 1) > slots.size()) {
			std::vector<Slot> ss(2 * slots.size());

			std::swap(slots, ss);
			size = 0;

			for (auto [k, v] : ss)
				if (k)
					put(k, v);
		}

		auto n = slots.size() - 1;
		auto i = key * 0x9E3779B97F4A7C15ULL >> std::countl_zero(n);

		for (; slots[i].key && slots[i].key != key; i = (i + 1) & n);

		if (!slots[i].key)
			++size;

		slots[i] = {key, value};
	}

	bool Lookup::test(Mask card_mask) const {
		return find(card_mask).has_value();
	}

	Value Lookup::query(Mask card_mask) const {
		if (auto v = find(card_mask))
			return *v;

		throw std::out_of_range{"no lookup entry"};
	}

	Lookup& Lookup::insert(
			const RankCounts& rank_counts,
			const SuitCounts& suit_counts
	) {
		Key k{};

		for (Ordinal o{}; o < rank_count; ++o) {
			k <<= suit_count;

			auto r = to_rank(o);

			if (rank_counts.contains(r))
				k |= rank_counts.at(r);
		}

		k <<= suit_count;

		for (auto [r, c] : rank_counts)
			if (c)
				card_mask_ |= mask(r) * suit_mask;

		for (auto sc : suit_counts)
			put(k | sc, value);

		++value;

		return *this;
	}

	static std::generator<Lookup::RankCounts> multisets(
			const std::vector<Rank>& ranks,
			Lookup::Counts& counts
	) {
		if (counts.empty())
			co_yield {};
		else {
			auto it = counts.begin();
			auto [k, v] = *it;

			counts.erase(it);

			auto rs = ranks;

			std::ranges::reverse(rs);

			for (auto c : combinations(rs, v)) {
				auto rs2 = ranks;
				auto end = rs2.end();

				for (auto r : c)
					end = std::remove(rs2.begin(), end, r);

				rs2.erase(end, rs2.end());

				for (auto ms : multisets(rs2, counts)) {
					for (auto r : c)
						ms[r] = k;

					co_yield ms;
				}
			}

			counts.emplace(k, v);
		}
	}

	Lookup& Lookup::insert_multisets(
			const Counts& counts,
			const SuitCounts& suit_counts
	) {
		auto cs = counts;
		auto rcss = multisets(ranks, cs)
			| std::ranges::to<std::vector>();

		std::ranges::reverse(rcss);

		for (auto rcs : rcss)
			insert(rcs, suit_counts);

		return *this;
	}

	Lookup& Lookup::insert_straights(
			Count count,
			const SuitCounts& suit_counts,
			bool wrap
	) {
		std::deque<Rank> rs{ranks.begin(), ranks.end()};

		if (wrap)
			rs.push_front(ranks.back());

		for (auto rs2 : rs | std::views::slide(count)) {
			RankCounts rcs;

			for (auto r : rs2)
				rcs[r] = 1;

			insert(rcs, suit_counts);
		}

		return *this;
	}

	namespace lookup {
		const Lookup standard = Lookup{ranks::standard}
			.insert_multisets({{1, 5}}, {2, 3, 4})
			.insert_multisets({{2, 1}, {1, 3}}, {2, 3, 4})
			.insert_multisets({{2, 2}, {1, 1}}, {2, 3, 4})
			.insert_multisets({{3, 1}, {1, 2}}, {3, 4})
			.insert_straights(5, {2, 3, 4})
			.insert_multisets({{1, 5}}, {1})
			.insert_multisets({{3, 1}, {2, 1}}, {3, 4})
			.insert_multisets({{4, 1}, {1, 1}}, {4})
			.insert_straights(5, {1});
		const Lookup standard2 = Lookup{ranks::standard}
			.insert_multisets({{1, 5}}, {2, 3, 4})
			.insert_multisets({{2, 1}, {1, 3}}, {2, 3, 4})
			.insert_multisets({{2, 2}, {1, 1}}, {2, 3, 4})
			.insert_multisets({{3, 1}, {1, 2}}, {3, 4})
			.insert_straights(5, {2, 3, 4}, false)
			.insert_multisets({{1, 5}}, {1})
			.insert_multisets({{3, 1}, {2, 1}}, {3, 4})
			.insert_multisets({{4, 1}, {1, 1}}, {4})
			.insert_straights(5, {1}, false);
		const Lookup short_deck_holdem = Lookup{
				ranks::short_deck_holdem,
			}
			.insert_multisets({{1, 5}}, {2, 3, 4})
			.insert_multisets({{2, 1}, {1, 3}}, {2, 3, 4})
			.insert_multisets({{2, 2}, {1, 1}}, {2, 3, 4})
			.insert_multisets({{3, 1}, {1, 2}}, {3, 4})
			.insert_straights(5, {2, 3, 4})
			.insert_multisets({{3, 1}, {2, 1}}, {3, 4})
			.insert_multisets({{1, 5}}, {1})
			.insert_multisets({{4, 1}, {1, 1}}, {4})
			.insert_straights(5, {1});
		const Lookup eight_or_better = Lookup{
				ranks::eight_or_better_low,
			}
			.insert_multisets({{1, 5}}, {1, 2, 3, 4});
		const Lookup regular = Lookup{ranks::regular}
			.insert_multisets({{1, 5}}, {1, 2, 3, 4})
			.insert_multisets({{2, 1}, {1, 3}}, {2, 3, 4})
			.insert_multisets({{2, 2}, {1, 1}}, {2, 3, 4})
			.insert_multisets({{3, 1}, {1, 2}}, {3, 4})
			.insert_multisets({{3, 1}, {2, 1}}, {3, 4})
			.insert_multisets({{4, 1}, {1, 1}}, {4});
		const Lookup badugi = Lookup{ranks::regular}
			.insert_multisets({{1, 4}}, {4})
			.insert_multisets({{1, 3}}, {3})
			.insert_multisets({{1, 2}}, {2})
			.insert_multisets({{1, 1}}, {1});
		const Lookup standard_badugi = Lookup{ranks::standard}
			.insert_multisets({{1, 4}}, {4})
			.insert_multisets({{1, 3}}, {3})
			.insert_multisets({{1, 2}}, {2})
			.insert_multisets({{1, 1}}, {1});
		const Lookup kuhn_poker = Lookup{ranks::kuhn_poker}
			.insert_multisets({{1, 1}}, {1});
		const Lookup leduc_holdem = Lookup{ranks::kuhn_poker}
			.insert_multisets({{1, 2}}, {1, 2})
			.insert_multisets({{2, 1}}, {2});
		const Lookup rhode_island_holdem = Lookup{ranks::standard}
			.insert_multisets({{1, 3}}, {2, 3})
			.insert_multisets({{2, 1}, {1, 1}}, {2, 3})
			.insert_multisets({{1, 3}}, {1})
			.insert_straights(3, {2, 3})
			.insert_multisets({{3, 1}}, {3})
			.insert_straights(3, {1});
		const Lookup numeral211_holdem = Lookup{
				ranks::numeral211_holdem,
			}
			.insert_multisets({{1, 3}}, {2, 3})
			.insert_multisets({{2, 1}, {1, 1}}, {2, 3})
			.insert_multisets({{1, 3}}, {1})
			.insert_straights(3, {2, 3})
			.insert_multisets({{3, 1}}, {3})
			.insert_straights(3, {1});
	}
}
