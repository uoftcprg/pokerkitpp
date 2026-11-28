#ifndef POKERKIT_LOOKUP_H
#define POKERKIT_LOOKUP_H

#include <pokerkit/utility.h>

#include <bit>
#include <cstddef>
#include <functional>
#include <map>
#include <ranges>
#include <unordered_map>
#include <vector>

namespace pokerkit {
	using Key = Mask;

	constexpr Key key(Mask card_mask) {
		Key k{};
		Key sm{};

		for (auto i = 0U; i < rank_count; ++i) {
			auto m = card_mask & suit_mask;

			k <<= suit_count;
			k |= std::popcount(m);
			sm |= m;
			card_mask >>= suit_count;
		}

		k <<= suit_count;
		k |= std::popcount(sm);

		return k;
	}

	using Value = int;

	class Lookup : public std::unordered_map<Key, Value> {
		Value value;
	public:
		using Count = std::size_t;
		using Counts = std::map<Count, Count, std::greater<>>;
		using RankCounts = std::unordered_map<Rank, Count>;
		using SuitCounts = std::vector<Count>;

		const std::vector<Rank> ranks;

		template<typename Ranks> Lookup(const Ranks& ranks) :
				std::unordered_map<Key, Value>{},
				value{},
				ranks{ranks | std::ranges::to<std::vector>()} {
		}

		bool test(Mask card_mask) const;
		Value query(Mask card_mask) const;
		Lookup& insert(
			const RankCounts& rank_counts,
			const SuitCounts& suit_counts
		);
		Lookup& insert_multisets(
			const Counts& counts,
			const SuitCounts& suit_counts
		);
		Lookup& insert_straights(
			Count count,
			const SuitCounts& suit_counts,
			bool wrap = true
		);
	};

	namespace lookup {
		extern const Lookup standard;
		extern const Lookup standard2;
		extern const Lookup short_deck_holdem;
		extern const Lookup eight_or_better;
		extern const Lookup regular;
		extern const Lookup badugi;
		extern const Lookup standard_badugi;
		extern const Lookup kuhn_poker;
		extern const Lookup leduc_holdem;
		extern const Lookup rhode_island_holdem;
		extern const Lookup numeral211_holdem;
	}
}

#endif
