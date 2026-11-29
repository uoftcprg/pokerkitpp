#include <pokerkit/hand.h>

#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <cstddef>
#include <limits>

namespace pokerkit {
	template<typename F> static void subsets(
			const Mask* card_masks,
			std::size_t count,
			std::size_t k,
			Mask card_mask,
			F& f
	) {
		if (!k)
			f(card_mask);
		else if (k == 1)
			for (std::size_t i{}; i < count; ++i)
				f(card_mask ^ card_masks[i]);
		else if (k == 2)
			for (std::size_t i{1}; i < count; ++i) {
				auto cm = card_mask ^ card_masks[i];

				for (std::size_t j{}; j < i; ++j)
					f(cm ^ card_masks[j]);
			}
		else
			for (auto i = k - 1; i < count; ++i)
				subsets(
					card_masks,
					i,
					k - 1,
					card_mask ^ card_masks[i],
					f
				);
	}

	template<typename F> static void subsets(
			Mask card_mask,
			std::size_t k,
			F f
	) {
		Mask cms[64];
		std::size_t n{};

		for (auto cm : bits(card_mask))
			cms[n++] = cm;

		if (n < k)
			return;

		if (n - k < k)
			subsets(cms, n, n - k, card_mask, f);
		else
			subsets(cms, n, k, Mask{}, f);
	}

	static Hand evaluate(
			const Lookup& lookup,
			bool low,
			Combination combination,
			Mask private_card_mask,
			Mask public_card_mask
	) {
		constexpr auto none = std::numeric_limits<Value>::min();
		auto best = none;
		auto update = [&](Mask card_mask) {
			if (auto v = lookup.find(card_mask))
				best = std::max(best, low ? -*v : *v);
		};
		auto m = lookup.card_mask();
		auto complete = [&](Mask card_mask) {
			subsets(
				public_card_mask & m,
				3,
				[&](Mask cm) {
					update(card_mask | cm);
				}
			);
		};
		auto cm = private_card_mask | public_card_mask;

		switch (combination) {
		case Combination::standard:
			subsets(cm & m, 5, update);

			break;
		case Combination::greek:
			complete(private_card_mask);

			break;
		case Combination::omaha:
			subsets(private_card_mask & m, 2, complete);

			break;
		case Combination::badugi:
			for (auto k = 4U; k; --k)
				subsets(cm & m, k, update);

			break;
		case Combination::singleton:
			update(cm);

			break;
		}

		return best == none ? Hand{} : Hand{best};
	}

	Hand Evaluator::operator()(
			Mask private_card_mask,
			Mask public_card_mask
	) const {
		return evaluate(
			lookup,
			low,
			combination,
			private_card_mask,
			public_card_mask
		);
	}

	Hand Evaluator::operator()(Mask card_mask) const {
		auto c = combination;

		if (c == Combination::greek || c == Combination::omaha)
			c = Combination::standard;

		return evaluate(lookup, low, c, card_mask, {});
	}

	namespace evaluator {
		const Evaluator standard_high{
			lookup::standard,
			false,
			Combination::standard,
		};
		const Evaluator standard_low{
			lookup::standard2,
			true,
			Combination::standard,
		};
		const Evaluator short_deck_holdem{
			lookup::short_deck_holdem,
			false,
			Combination::standard,
		};
		const Evaluator eight_or_better_low{
			lookup::eight_or_better,
			true,
			Combination::standard,
		};
		const Evaluator regular_low{
			lookup::regular,
			true,
			Combination::standard,
		};
		const Evaluator greek{
			lookup::standard,
			false,
			Combination::greek,
		};
		const Evaluator omaha{
			lookup::standard,
			false,
			Combination::omaha,
		};
		const Evaluator omaha_eight_or_better_low{
			lookup::eight_or_better,
			true,
			Combination::omaha,
		};
		const Evaluator badugi{
			lookup::badugi,
			true,
			Combination::badugi,
		};
		const Evaluator standard_badugi{
			lookup::standard_badugi,
			true,
			Combination::badugi,
		};
		const Evaluator kuhn_poker{
			lookup::kuhn_poker,
			false,
			Combination::singleton,
		};
		const Evaluator leduc_holdem{
			lookup::leduc_holdem,
			false,
			Combination::singleton,
		};
		const Evaluator rhode_island_holdem{
			lookup::rhode_island_holdem,
			false,
			Combination::singleton,
		};
		const Evaluator numeral211_holdem{
			lookup::numeral211_holdem,
			false,
			Combination::singleton,
		};
	}
}
