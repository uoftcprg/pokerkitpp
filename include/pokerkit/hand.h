#ifndef POKERKIT_HAND_H
#define POKERKIT_HAND_H

#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <optional>

namespace pokerkit {
	enum class Combination {standard, greek, omaha, badugi, singleton};

	typedef std::optional<Value> Hand;

	class Table {
		using Entry = std::int16_t;

		static constexpr auto none = std::numeric_limits<Entry>::min();
		static constexpr auto shift = 13;
		static constexpr std::size_t row_count{1 << 12};
		static constexpr std::size_t entry_count{1 << 17};
		static constexpr auto few = 1ULL << 54;
		static constexpr auto many = 1ULL << 61;
		static constexpr auto flush_mask = 0x8888ULL << 32;
		static constexpr auto check = few | many | flush_mask;
		static constexpr auto unit = (1ULL << 48) + (1ULL << 55);
		static constexpr auto bias = (0x3333ULL << 32) + (59ULL << 48)
			+ (55ULL << 55);

		struct Layout {
			std::array<std::array<Mask, 256>, 7> terms;
			std::array<std::int32_t, row_count> offsets;
			std::array<Entry, entry_count> values;
			std::array<Entry, 1 << rank_count> flushes;
		};

		static Layout empty;

		const Lookup& lookup;
		const bool low;
		mutable std::atomic<const Layout*> layout;
		mutable std::mutex mutex;
		mutable Mask mask;
		mutable bool suited;

		static Mask compress(Mask rank_bits);
		void build() const;
		Hand resolve(Mask card_mask, Mask tally) const;
		Hand enumerate(Mask card_mask) const;
		template<bool Low> Hand evaluate(
			const Layout& layout,
			Mask card_mask,
			Mask tally
		) const;
	public:
		constexpr Table(const Lookup& lookup, bool low) :
				lookup{lookup},
				low{low},
				layout{&empty},
				mutex{},
				mask{},
				suited{} {
		}

		Mask tally(Mask card_mask) const;
		template<bool Low>
		Hand evaluate(Mask card_mask, Mask tally) const;
		template<bool Low> Hand evaluate(Mask card_mask) const;
		Hand operator()(Mask card_mask) const;
	};

	struct Evaluator {
		const Lookup& lookup;
		const bool low;
		const Combination combination;
		const Table* const table{};

		Hand enumerate(
			Combination combination,
			Mask private_card_mask,
			Mask public_card_mask
		) const;
		Hand operator()(
			Mask private_card_mask,
			Mask public_card_mask
		) const;
		Hand operator()(Mask card_mask) const;
	};

	inline Mask Table::compress(Mask rank_bits) {
		auto m = (rank_bits | rank_bits >> 3) & 0x0303030303030303ULL;

		m = (m | m >> 6) & 0x000F000F000F000FULL;
		m = (m | m >> 12) & 0x000000FF000000FFULL;

		return (m | m >> 24) & 0xFFFF;
	}

	template<bool Low> inline Hand Table::evaluate(
			const Layout& layout,
			Mask card_mask,
			Mask tally
	) const {
		const auto& [ts, os, vs, fs] = layout;
		auto t = tally + few;
		auto k = static_cast<std::uint32_t>(t);

		if (t & check) [[unlikely]] {
			if (t & (few | many) || !suited)
				return resolve(card_mask, t);

			auto f = std::countr_zero(t & flush_mask);
			auto s = f / suit_count % suit_count;
			auto m = compress((card_mask & mask) >> s & rank_mask);
			Value v = std::max(vs[k + os[k >> shift]], fs[m]);

			return Low && v == none ? Hand{} : Hand{v};
		}

		Value v = vs[k + os[k >> shift]];

		if constexpr (Low)
			if (v == none) [[unlikely]]
				return {};

		return v;
	}

	template<bool Low> inline Hand Table::evaluate(
			Mask card_mask,
			Mask tally
	) const {
		return evaluate<Low>(
			*layout.load(std::memory_order_acquire),
			card_mask,
			tally
		);
	}

	template<bool Low> inline Hand Table::evaluate(Mask card_mask) const {
		const auto* p = layout.load(std::memory_order_acquire);
		const auto& ts = p->terms;
		auto l = static_cast<std::uint32_t>(card_mask);
		auto h = static_cast<std::uint32_t>(card_mask >> 32);
		auto t = ts[0][l & 0xFF] + ts[1][l >> 8 & 0xFF];

		t += ts[2][l >> 16 & 0xFF] + ts[3][l >> 24];
		t += ts[4][h & 0xFF] + ts[5][h >> 8 & 0xFF];
		t += ts[6][h >> 16 & 0xFF];

		return evaluate<Low>(*p, card_mask, t);
	}

	inline Hand Table::operator()(Mask card_mask) const {
		if (low)
			return evaluate<true>(card_mask);

		return evaluate<false>(card_mask);
	}

	inline Hand Evaluator::operator()(
			Mask private_card_mask,
			Mask public_card_mask
	) const {
		auto cm = private_card_mask | public_card_mask;

		if (combination == Combination::standard && table)
			return low ? table->evaluate<true>(cm)
				: table->evaluate<false>(cm);

		return enumerate(
			combination,
			private_card_mask,
			public_card_mask
		);
	}

	inline Hand Evaluator::operator()(Mask card_mask) const {
		auto c = combination;

		if (table)
			return low ? table->evaluate<true>(card_mask)
				: table->evaluate<false>(card_mask);

		if (c == Combination::greek || c == Combination::omaha)
			c = Combination::standard;

		return enumerate(c, card_mask, {});
	}

	namespace tables {
		extern const Table standard_high;
		extern const Table standard_low;
		extern const Table short_deck_holdem;
		extern const Table eight_or_better_low;
		extern const Table regular_low;
	}

	namespace evaluator {
		inline constexpr Evaluator standard_high{
			lookup::standard,
			false,
			Combination::standard,
			&tables::standard_high,
		};
		inline constexpr Evaluator standard_low{
			lookup::standard2,
			true,
			Combination::standard,
			&tables::standard_low,
		};
		inline constexpr Evaluator short_deck_holdem{
			lookup::short_deck_holdem,
			false,
			Combination::standard,
			&tables::short_deck_holdem,
		};
		inline constexpr Evaluator eight_or_better_low{
			lookup::eight_or_better,
			true,
			Combination::standard,
			&tables::eight_or_better_low,
		};
		inline constexpr Evaluator regular_low{
			lookup::regular,
			true,
			Combination::standard,
			&tables::regular_low,
		};
		inline constexpr Evaluator greek{
			lookup::standard,
			false,
			Combination::greek,
			&tables::standard_high,
		};
		inline constexpr Evaluator omaha{
			lookup::standard,
			false,
			Combination::omaha,
			&tables::standard_high,
		};
		inline constexpr Evaluator omaha_eight_or_better_low{
			lookup::eight_or_better,
			true,
			Combination::omaha,
			&tables::eight_or_better_low,
		};
		inline constexpr Evaluator badugi{
			lookup::badugi,
			true,
			Combination::badugi,
		};
		inline constexpr Evaluator standard_badugi{
			lookup::standard_badugi,
			true,
			Combination::badugi,
		};
		inline constexpr Evaluator kuhn_poker{
			lookup::kuhn_poker,
			false,
			Combination::singleton,
		};
		inline constexpr Evaluator leduc_holdem{
			lookup::leduc_holdem,
			false,
			Combination::singleton,
		};
		inline constexpr Evaluator rhode_island_holdem{
			lookup::rhode_island_holdem,
			false,
			Combination::singleton,
		};
		inline constexpr Evaluator numeral211_holdem{
			lookup::numeral211_holdem,
			false,
			Combination::singleton,
		};
	}
}

#endif
