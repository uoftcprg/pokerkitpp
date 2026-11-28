#include <pokerkit/lookup.h>

#include <pokerkit/utility.h>

#include <algorithm>
#include <deque>
#include <generator>
#include <ranges>
#include <vector>

namespace pokerkit {
	bool Lookup::test(Mask card_mask) const {
		return contains(key(card_mask));
	}

	Value Lookup::query(Mask card_mask) const {
		return at(key(card_mask));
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

		for (auto sc : suit_counts)
			(*this)[k | sc] = value;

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
