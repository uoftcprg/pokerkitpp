#ifndef POKERKIT_GAME_H
#define POKERKIT_GAME_H

#include <pokerkit/hand.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <random>
#include <vector>

namespace pokerkit {
	class Values {
		std::optional<Chip> value;
		std::vector<Chip> values;
	public:
		Values(Chip value);
		Values(std::initializer_list<Chip> values);
		Values(const std::vector<Chip>& values);

		std::vector<Chip> operator()(std::size_t count) const;
	};

	struct Poker {
		const bool automate;
		const Limit limit;
		const std::vector<Street> streets;
		const std::vector<Mask> deck;
		const std::vector<Evaluator> evaluators;
		const Values antes;
		const Values blind_straddles;
		const Chip bring_in;

		State operator()(
			const Values& starting_stacks,
			std::size_t player_count
		) const;
		template<std::uniform_random_bit_generator Generator>
		State operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			Generator& generator
		) const;

		bool button_status() const;
		std::size_t max_private_card_count() const;
		std::size_t max_down_card_count() const;
		std::size_t max_up_card_count() const;
		std::size_t max_public_card_count() const;
		Chip small_bet() const;
		Chip big_bet() const;
		Chip min_bet() const;
	};

	struct FixedLimitTexasHoldem : Poker {
		FixedLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct NoLimitTexasHoldem : Poker {
		NoLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct NoLimitRoyalHoldem : Poker {
		NoLimitRoyalHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct NoLimitShortDeckHoldem : Poker {
		NoLimitShortDeckHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct PotLimitOmahaHoldem : Poker {
		PotLimitOmahaHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct FixedLimitOmahaHoldemHighLowSplitEightOrBetter : Poker {
		FixedLimitOmahaHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct FixedLimitSevenCardStud : Poker {
		FixedLimitSevenCardStud(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct FixedLimitSevenCardStudHighLowSplitEightOrBetter : Poker {
		FixedLimitSevenCardStudHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct FixedLimitRazz : Poker {
		FixedLimitRazz(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct NoLimitDeuceToSevenLowballSingleDraw : Poker {
		NoLimitDeuceToSevenLowballSingleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct FixedLimitDeuceToSevenLowballTripleDraw : Poker {
		FixedLimitDeuceToSevenLowballTripleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct FixedLimitBadugi : Poker {
		FixedLimitBadugi(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
		);
	};

	struct KuhnPoker : Poker {
		KuhnPoker(bool automate, const Values& antes = 1, Chip bet = 1);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 2,
			std::size_t player_count = 2
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 1,
			Chip bet = 1,
			const Values& starting_stacks = 2,
			std::size_t player_count = 2
		);
	};

	struct LeducHoldem : Poker {
		LeducHoldem(
			bool automate,
			const Values& antes = 1,
			Chip small_bet = 2,
			Chip big_bet = 4
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 13,
			std::size_t player_count = 2
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 1,
			Chip small_bet = 2,
			Chip big_bet = 4,
			const Values& starting_stacks = 13,
			std::size_t player_count = 2
		);
	};

	struct RhodeIslandHoldem : Poker {
		RhodeIslandHoldem(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 155,
			std::size_t player_count = 2
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			const Values& starting_stacks = 155,
			std::size_t player_count = 2
		);
	};

	struct RoyalRhodeIslandHoldem : Poker {
		RoyalRhodeIslandHoldem(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 155,
			std::size_t player_count = 2
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			const Values& starting_stacks = 155,
			std::size_t player_count = 2
		);
	};

	struct Numeral211Holdem : Poker {
		Numeral211Holdem(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 205,
			std::size_t player_count = 2
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			const Values& starting_stacks = 205,
			std::size_t player_count = 2
		);
	};

	template<std::uniform_random_bit_generator Generator>
	State Poker::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			Generator& generator
	) const {
		auto d = deck;

		std::ranges::shuffle(d, generator);

		return {
			limit,
			streets,
			d,
			evaluators,
			antes(player_count),
			blind_straddles(player_count),
			bring_in,
			starting_stacks(player_count),
			automate,
		};
	}
}

#endif
