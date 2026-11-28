#include <pokerkit/hand.h>

#include <algorithm>
#include <functional>
#include <generator>
#include <ranges>
#include <vector>
#include <algorithm>

namespace pokerkit {
	static std::generator<Mask> standard_combinations(
			Mask private_card_mask,
			Mask public_card_mask
	) {
		auto cm = private_card_mask | public_card_mask;

		co_yield std::ranges::elements_of(submasks(cm, 5));
	}

	static std::generator<Mask> greek_combinations(
			Mask private_card_mask,
			Mask public_card_mask
	) {
		for (auto cm : submasks(public_card_mask, 3))
			co_yield private_card_mask | cm;
	}

	static std::generator<Mask> omaha_combinations(
			Mask private_card_mask,
			Mask public_card_mask
	) {
		for (auto cm : submasks(private_card_mask, 2))
			co_yield std::ranges::elements_of(
				greek_combinations(cm, public_card_mask)
			);
	}

	static std::generator<Mask> badugi_combinations(
			Mask private_card_mask,
			Mask public_card_mask
	) {
		auto cm = private_card_mask | public_card_mask;

		for (auto k = 4; k >= 1; --k)
			co_yield std::ranges::elements_of(submasks(cm, k));
	}

	static std::generator<Mask> singleton_combinations(
			Mask private_card_mask,
			Mask public_card_mask
	) {
		co_yield private_card_mask | public_card_mask;
	}

	Hand evaluate(
			const Lookup& lookup,
			bool low,
			Mask private_card_mask,
			Mask public_card_mask,
			std::function<std::generator<Mask>(Mask, Mask)>
				combinations
	) {
		using namespace std::placeholders;

		auto vs = combinations(private_card_mask, public_card_mask)
			| std::views::filter(
				std::bind(&Lookup::test, &lookup, _1)
			)
			| std::views::transform(
				std::bind(&Lookup::query, &lookup, _1)
			)
			| std::ranges::to<std::vector>();
		Hand h;

		if (!vs.empty()) {
			if (low)
				h = -std::ranges::max(vs, {}, std::negate{});
			else
				h = std::ranges::max(vs);
		}

		return h;
	}

	Hand Evaluator::operator()(
			Mask private_card_mask,
			Mask public_card_mask
	) const {
		static std::function<std::generator<Mask>(Mask, Mask)> cs[]{
			standard_combinations,
			greek_combinations,
			omaha_combinations,
			badugi_combinations,
			singleton_combinations,
		};

		return evaluate(
			lookup,
			low,
			private_card_mask,
			public_card_mask,
			cs[std::to_underlying(combination)]
		);
	}

	Hand Evaluator::operator()(Mask card_mask) const {
		static std::function<std::generator<Mask>(Mask, Mask)> cs[]{
			standard_combinations,
			standard_combinations,
			standard_combinations,
			badugi_combinations,
			singleton_combinations,
		};

		return evaluate(
			lookup,
			low,
			card_mask,
			{},
			cs[std::to_underlying(combination)]
		);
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
