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
#include <utility>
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
		const bool open_pair_big_bet;
		const bool full_blind_straddle;
		const bool pot_limit_overbet;

		State operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record = false
		) const;
		template<std::uniform_random_bit_generator Generator>
		State operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			Generator& generator,
			bool record = false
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
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct HeadsUpFixedLimitTexasHoldem : Poker {
		HeadsUpFixedLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct NoLimitTexasHoldem : Poker {
		NoLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct NoLimitRoyalHoldem : Poker {
		NoLimitRoyalHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct NoLimitShortDeckHoldem : Poker {
		NoLimitShortDeckHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct PotLimitOmahaHoldem : Poker {
		PotLimitOmahaHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitOmahaHoldemHighLowSplitEightOrBetter : Poker {
		FixedLimitOmahaHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct PotLimitOmahaHoldemHighLowSplitEightOrBetter : Poker {
		PotLimitOmahaHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct PotLimitBigOHoldemHighLowSplitEightOrBetter : Poker {
		PotLimitBigOHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct NoLimitTexasHoldemBombPot : Poker {
		NoLimitTexasHoldemBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct PotLimitOmahaHoldemBombPot : Poker {
		PotLimitOmahaHoldemBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot : Poker {
		PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot : Poker {
		PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitSevenCardStud : Poker {
		FixedLimitSevenCardStud(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitSevenCardStudHighLowSplitEightOrBetter : Poker {
		FixedLimitSevenCardStudHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitSevenCardStudHighLowSplitRegular : Poker {
		FixedLimitSevenCardStudHighLowSplitRegular(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitRazz : Poker {
		FixedLimitRazz(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct NoLimitDeuceToSevenLowballSingleDraw : Poker {
		NoLimitDeuceToSevenLowballSingleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct NoLimitFiveCardSingleDraw : Poker {
		NoLimitFiveCardSingleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitDeuceToSevenLowballTripleDraw : Poker {
		FixedLimitDeuceToSevenLowballTripleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitAceToFiveLowballTripleDraw : Poker {
		FixedLimitAceToFiveLowballTripleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitBadugi : Poker {
		FixedLimitBadugi(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct FixedLimitBadacey : Poker {
		FixedLimitBadacey(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		static State create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct KuhnPoker : Poker {
		KuhnPoker(
			bool automate,
			const Values& antes = 1,
			Chip bet = 1,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 2,
			std::size_t player_count = 2,
			bool record = false
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 1,
			Chip bet = 1,
			const Values& starting_stacks = 2,
			std::size_t player_count = 2,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct LeducHoldem : Poker {
		LeducHoldem(
			bool automate,
			const Values& antes = 1,
			Chip small_bet = 2,
			Chip big_bet = 4,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 13,
			std::size_t player_count = 2,
			bool record = false
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 1,
			Chip small_bet = 2,
			Chip big_bet = 4,
			const Values& starting_stacks = 13,
			std::size_t player_count = 2,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct RhodeIslandHoldem : Poker {
		RhodeIslandHoldem(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 155,
			std::size_t player_count = 2,
			bool record = false
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			const Values& starting_stacks = 155,
			std::size_t player_count = 2,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct RoyalRhodeIslandHoldem : Poker {
		RoyalRhodeIslandHoldem(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 155,
			std::size_t player_count = 2,
			bool record = false
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			const Values& starting_stacks = 155,
			std::size_t player_count = 2,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	struct Numeral211Holdem : Poker {
		Numeral211Holdem(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);

		using Poker::operator();
		State operator()(
			const Values& starting_stacks = 205,
			std::size_t player_count = 2,
			bool record = false
		) const;

		static State create_state(
			bool automate,
			const Values& antes = 5,
			Chip small_bet = 10,
			Chip big_bet = 20,
			const Values& starting_stacks = 205,
			std::size_t player_count = 2,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false
		);
	};

	template<std::uniform_random_bit_generator Generator>
	State Poker::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			Generator& generator,
			bool record
	) const {
		auto d = deck;

		std::ranges::shuffle(d, generator);

		return {
			limit,
			streets,
			std::move(d),
			evaluators,
			antes(player_count),
			blind_straddles(player_count),
			bring_in,
			starting_stacks(player_count),
			automate,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
			record,
		};
	}
}

#endif
