#ifndef POKERKIT_HAND_H
#define POKERKIT_HAND_H

#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <optional>

namespace pokerkit {
	enum class Combination {standard, greek, omaha, badugi, singleton};

	typedef std::optional<Value> Hand;

	struct Evaluator {
		const Lookup& lookup;
		const bool low;
		const Combination combination;

		Hand operator()(
			Mask private_card_mask,
			Mask public_card_mask
		) const;
		Hand operator()(Mask card_mask) const;
	};

	namespace evaluator {
		extern const Evaluator standard_high;
		extern const Evaluator standard_low;
		extern const Evaluator short_deck_holdem;
		extern const Evaluator eight_or_better_low;
		extern const Evaluator regular_low;
		extern const Evaluator greek;
		extern const Evaluator omaha;
		extern const Evaluator omaha_eight_or_better_low;
		extern const Evaluator badugi;
		extern const Evaluator standard_badugi;
		extern const Evaluator kuhn_poker;
		extern const Evaluator leduc_holdem;
		extern const Evaluator rhode_island_holdem;
		extern const Evaluator numeral211_holdem;
	}
}

#endif
