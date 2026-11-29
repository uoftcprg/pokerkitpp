#ifndef POKERKIT_LOOKUP_H
#define POKERKIT_LOOKUP_H

#include <pokerkit/utility.h>

#include <bit>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <ranges>
#include <unordered_map>
#include <vector>

namespace pokerkit {
	using Key = Mask;

	constexpr Key key(Mask card_mask) {
		constexpr auto nm = 0x0F0F0F0F0F0F0F0FULL;
		auto m = card_mask & 0xFFFFFFFFFFFFFULL;
		auto c = m - (m >> 1 & 0x5555555555555ULL);
		auto s = m | m >> 32;

		c = (c & 0x3333333333333ULL) + (c >> 2 & 0x3333333333333ULL);
		c = std::byteswap((c & nm) << 4 | (c >> 4 & nm));
		s |= s >> 16;
		s |= s >> 8;
		s |= s >> 4;

		return c >> 8 | std::popcount(s & suit_mask);
	}

	using Value = int;

	class Lookup {
		struct Slot {
			Key key;
			Value value;
		};

		std::vector<Slot> slots;
		std::size_t size;
		Value value;
		Mask card_mask_;

		void put(Key key, Value value);
	public:
		using Count = std::size_t;
		using Counts = std::map<Count, Count, std::greater<>>;
		using RankCounts = std::unordered_map<Rank, Count>;
		using SuitCounts = std::vector<Count>;

		const std::vector<Rank> ranks;

		template<typename Ranks> Lookup(const Ranks& ranks) :
				slots(16),
				size{},
				value{},
				card_mask_{},
				ranks{ranks | std::ranges::to<std::vector>()} {
		}

		Mask card_mask() const;
		std::optional<Value> find(Mask card_mask) const;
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

	inline Mask Lookup::card_mask() const {
		return card_mask_;
	}

	inline std::optional<Value> Lookup::find(Mask card_mask) const {
		auto k = key(card_mask);
		auto n = slots.size() - 1;
		auto i = k * 0x9E3779B97F4A7C15ULL >> std::countl_zero(n);

		for (; slots[i].key; i = (i + 1) & n)
			if (slots[i].key == k)
				return slots[i].value;

		return std::nullopt;
	}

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
