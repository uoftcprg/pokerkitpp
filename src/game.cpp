#include <pokerkit/game.h>

#include <stdexcept>

namespace pokerkit {
	namespace {
		std::vector<Street> holdem(
				std::size_t private_deal_count,
				Chip small_bet,
				Chip big_bet,
				std::optional<std::size_t> max_bet_raise_count
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count;

			return {
				{fs, 0, false, o, small_bet, c},
				{{}, 3, false, o, small_bet, c},
				{{}, 1, false, o, big_bet, c},
				{{}, 1, false, o, big_bet, c},
			};
		}

		std::vector<Street> bomb_pot(
				std::size_t private_deal_count,
				Chip min_bet,
				std::optional<std::size_t> max_bet_raise_count
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count;

			return {
				{fs, 3, false, o, min_bet, c},
				{{}, 1, false, o, min_bet, c},
				{{}, 1, false, o, min_bet, c},
			};
		}

		std::vector<Street> seven_card_stud(
				bool low,
				bool high_card,
				Chip small_bet,
				Chip big_bet
		) {
			auto d = Face::down;
			auto u = Face::up;
			auto f = low ? Open::high_card : Open::low_card;
			auto o = low ? Open::low_hand : Open::high_hand;
			std::optional<std::size_t> c{5};

			if (high_card)
				o = Open::high_hand_then_high_card;

			return {
				{{d, d, u}, 0, false, f, small_bet, c},
				{{u}, 0, false, o, small_bet, c},
				{{u}, 0, false, o, big_bet, c},
				{{u}, 0, false, o, big_bet, c},
				{{d}, 0, false, o, big_bet, c},
			};
		}

		std::vector<Street> single_draw(
				std::size_t private_deal_count,
				Chip min_bet,
				std::optional<std::size_t> max_bet_raise_count
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count;

			return {
				{fs, 0, false, o, min_bet, c},
				{{}, 0, true, o, min_bet, c},
			};
		}

		std::vector<Street> triple_draw(
				std::size_t private_deal_count,
				Chip small_bet,
				Chip big_bet,
				std::optional<std::size_t> max_bet_raise_count
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count;

			return {
				{fs, 0, false, o, small_bet, c},
				{{}, 0, true, o, small_bet, c},
				{{}, 0, true, o, big_bet, c},
				{{}, 0, true, o, big_bet, c},
			};
		}

		std::vector<Street> kuhn_poker(Chip bet) {
			auto o = Open::position;

			return {{{Face::down}, 0, false, o, bet, 1}};
		}

		std::vector<Street> leduc_holdem(Chip small_bet, Chip big_bet) {
			auto o = Open::position;

			return {
				{{Face::down}, 0, false, o, small_bet, 2},
				{{}, 1, false, o, big_bet, 2},
			};
		}

		std::vector<Street> rhode_island_holdem(
				Chip small_bet,
				Chip big_bet,
				std::size_t count
		) {
			auto o = Open::position;
			std::optional<std::size_t> c{count};

			return {
				{{Face::down}, 0, false, o, small_bet, c},
				{{}, 1, false, o, big_bet, c},
				{{}, 1, false, o, big_bet, c},
			};
		}
	}

	Values::Values(Chip value) : value{value}, values{} {
	}

	Values::Values(std::initializer_list<Chip> values) :
			value{},
			values{values} {
	}

	Values::Values(const std::vector<Chip>& values) :
			value{},
			values{values} {
	}

	std::vector<Chip> Values::operator()(std::size_t count) const {
		std::vector<Chip> vs(count, value.value_or(0));

		if (!value)
			std::copy_n(
				values.begin(),
				std::min(count, values.size()),
				vs.begin()
			);

		return vs;
	}

	State Poker::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record
	) const {
		return {
			limit,
			streets,
			deck,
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

	bool Poker::button_status() const {
		for (const auto& s : streets)
			if (s.open == Open::position)
				return true;

		return false;
	}

	std::size_t Poker::max_private_card_count() const {
		std::size_t c{};

		for (const auto& s : streets)
			c += s.private_deal_faces.size();

		return c;
	}

	std::size_t Poker::max_down_card_count() const {
		std::size_t c{};

		for (const auto& s : streets)
			for (auto f : s.private_deal_faces)
				c += f == Face::down;

		return c;
	}

	std::size_t Poker::max_up_card_count() const {
		std::size_t c{};

		for (const auto& s : streets)
			for (auto f : s.private_deal_faces)
				c += f == Face::up;

		return c;
	}

	std::size_t Poker::max_public_card_count() const {
		std::size_t c{};

		for (const auto& s : streets)
			c += s.public_deal_count;

		return c;
	}

	Chip Poker::small_bet() const {
		return streets.at(0).min_bet_raise;
	}

	Chip Poker::big_bet() const {
		return streets.at(streets.size() - 1).min_bet_raise;
	}

	Chip Poker::min_bet() const {
		if (small_bet() != big_bet())
			throw std::logic_error{"unequal small and big bets"};

		return small_bet();
	}

	FixedLimitTexasHoldem::FixedLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				holdem(2, small_bet, big_bet, 5),
				deck::standard,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitTexasHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitTexasHoldem{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	HeadsUpFixedLimitTexasHoldem::HeadsUpFixedLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				holdem(2, small_bet, big_bet, {}),
				deck::standard,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State HeadsUpFixedLimitTexasHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return HeadsUpFixedLimitTexasHoldem{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	NoLimitTexasHoldem::NoLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::no,
				holdem(2, min_bet, min_bet, {}),
				deck::standard,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State NoLimitTexasHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return NoLimitTexasHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	NoLimitRoyalHoldem::NoLimitRoyalHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::no,
				holdem(2, min_bet, min_bet, {}),
				deck::royal_poker,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State NoLimitRoyalHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return NoLimitRoyalHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	NoLimitShortDeckHoldem::NoLimitShortDeckHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::no,
				holdem(2, min_bet, min_bet, {}),
				deck::short_deck_holdem,
				{evaluator::short_deck_holdem},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State NoLimitShortDeckHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return NoLimitShortDeckHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	PotLimitOmahaHoldem::PotLimitOmahaHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::pot,
				holdem(4, min_bet, min_bet, {}),
				deck::standard,
				{evaluator::omaha},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State PotLimitOmahaHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return PotLimitOmahaHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitOmahaHoldemHighLowSplitEightOrBetter::
	FixedLimitOmahaHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				holdem(4, small_bet, big_bet, 5),
				deck::standard,
				{
					evaluator::omaha,
					evaluator::omaha_eight_or_better_low,
				},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitOmahaHoldemHighLowSplitEightOrBetter::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitOmahaHoldemHighLowSplitEightOrBetter{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	PotLimitOmahaHoldemHighLowSplitEightOrBetter::
	PotLimitOmahaHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::pot,
				holdem(4, min_bet, min_bet, {}),
				deck::standard,
				{
					evaluator::omaha,
					evaluator::omaha_eight_or_better_low,
				},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State PotLimitOmahaHoldemHighLowSplitEightOrBetter::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return PotLimitOmahaHoldemHighLowSplitEightOrBetter{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	PotLimitBigOHoldemHighLowSplitEightOrBetter::
	PotLimitBigOHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::pot,
				holdem(5, min_bet, min_bet, {}),
				deck::standard,
				{
					evaluator::omaha,
					evaluator::omaha_eight_or_better_low,
				},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State PotLimitBigOHoldemHighLowSplitEightOrBetter::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return PotLimitBigOHoldemHighLowSplitEightOrBetter{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	NoLimitTexasHoldemBombPot::NoLimitTexasHoldemBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::no,
				bomb_pot(2, min_bet, {}),
				deck::standard,
				{evaluator::standard_high},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State NoLimitTexasHoldemBombPot::create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return NoLimitTexasHoldemBombPot{
			automate,
			antes,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	PotLimitOmahaHoldemBombPot::PotLimitOmahaHoldemBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::pot,
				bomb_pot(4, min_bet, {}),
				deck::standard,
				{evaluator::omaha},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State PotLimitOmahaHoldemBombPot::create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return PotLimitOmahaHoldemBombPot{
			automate,
			antes,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot::
	PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::pot,
				bomb_pot(4, min_bet, {}),
				deck::standard,
				{
					evaluator::omaha,
					evaluator::omaha_eight_or_better_low,
				},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot::create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot{
			automate,
			antes,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot::
	PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot(
			bool automate,
			const Values& antes,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::pot,
				bomb_pot(5, min_bet, {}),
				deck::standard,
				{
					evaluator::omaha,
					evaluator::omaha_eight_or_better_low,
				},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot::create_state(
			bool automate,
			const Values& antes,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot{
			automate,
			antes,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitSevenCardStud::FixedLimitSevenCardStud(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(
					false,
					true,
					small_bet,
					big_bet
				),
				deck::standard,
				{evaluator::standard_high},
				antes,
				0,
				bring_in,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitSevenCardStud::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitSevenCardStud{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitSevenCardStudHighLowSplitEightOrBetter::
	FixedLimitSevenCardStudHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(
					false,
					false,
					small_bet,
					big_bet
				),
				deck::standard,
				{
					evaluator::standard_high,
					evaluator::eight_or_better_low,
				},
				antes,
				0,
				bring_in,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitSevenCardStudHighLowSplitEightOrBetter::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitSevenCardStudHighLowSplitEightOrBetter{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitSevenCardStudHighLowSplitRegular::
	FixedLimitSevenCardStudHighLowSplitRegular(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(
					true,
					false,
					small_bet,
					big_bet
				),
				deck::standard,
				{
					evaluator::standard_high,
					evaluator::regular_low,
				},
				antes,
				0,
				bring_in,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitSevenCardStudHighLowSplitRegular::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitSevenCardStudHighLowSplitRegular{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitRazz::FixedLimitRazz(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(
					true,
					false,
					small_bet,
					big_bet
				),
				deck::regular,
				{evaluator::regular_low},
				antes,
				0,
				bring_in,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitRazz::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitRazz{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	NoLimitDeuceToSevenLowballSingleDraw::
	NoLimitDeuceToSevenLowballSingleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::no,
				single_draw(5, min_bet, {}),
				deck::standard,
				{evaluator::standard_low},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State NoLimitDeuceToSevenLowballSingleDraw::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return NoLimitDeuceToSevenLowballSingleDraw{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	NoLimitFiveCardSingleDraw::NoLimitFiveCardSingleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::no,
				single_draw(5, min_bet, {}),
				deck::standard,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State NoLimitFiveCardSingleDraw::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return NoLimitFiveCardSingleDraw{
			automate,
			antes,
			blind_straddles,
			min_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitDeuceToSevenLowballTripleDraw::
	FixedLimitDeuceToSevenLowballTripleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				triple_draw(5, small_bet, big_bet, 5),
				deck::standard,
				{evaluator::standard_low},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitDeuceToSevenLowballTripleDraw::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitDeuceToSevenLowballTripleDraw{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitAceToFiveLowballTripleDraw::
	FixedLimitAceToFiveLowballTripleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				triple_draw(5, small_bet, big_bet, 5),
				deck::regular,
				{evaluator::regular_low},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitAceToFiveLowballTripleDraw::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitAceToFiveLowballTripleDraw{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitBadugi::FixedLimitBadugi(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				triple_draw(4, small_bet, big_bet, 5),
				deck::regular,
				{evaluator::badugi},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitBadugi::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitBadugi{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	FixedLimitBadacey::FixedLimitBadacey(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				triple_draw(5, small_bet, big_bet, 5),
				deck::regular,
				{
					evaluator::badugi,
					evaluator::regular_low,
				},
				antes,
				blind_straddles,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State FixedLimitBadacey::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return FixedLimitBadacey{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	KuhnPoker::KuhnPoker(
			bool automate,
			const Values& antes,
			Chip bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				kuhn_poker(bet),
				deck::kuhn_poker,
				{evaluator::kuhn_poker},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State KuhnPoker::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record
	) const {
		return Poker::operator()(starting_stacks, player_count, record);
	}

	State KuhnPoker::create_state(
			bool automate,
			const Values& antes,
			Chip bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return KuhnPoker{
			automate,
			antes,
			bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	LeducHoldem::LeducHoldem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				leduc_holdem(small_bet, big_bet),
				deck::leduc_holdem,
				{evaluator::leduc_holdem},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State LeducHoldem::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record
	) const {
		return Poker::operator()(starting_stacks, player_count, record);
	}

	State LeducHoldem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return LeducHoldem{
			automate,
			antes,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	RhodeIslandHoldem::RhodeIslandHoldem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				rhode_island_holdem(small_bet, big_bet, 3),
				deck::standard,
				{evaluator::rhode_island_holdem},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State RhodeIslandHoldem::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record
	) const {
		return Poker::operator()(starting_stacks, player_count, record);
	}

	State RhodeIslandHoldem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return RhodeIslandHoldem{
			automate,
			antes,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	RoyalRhodeIslandHoldem::RoyalRhodeIslandHoldem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				rhode_island_holdem(small_bet, big_bet, 3),
				deck::royal_poker,
				{evaluator::rhode_island_holdem},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State RoyalRhodeIslandHoldem::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record
	) const {
		return Poker::operator()(starting_stacks, player_count, record);
	}

	State RoyalRhodeIslandHoldem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return RoyalRhodeIslandHoldem{
			automate,
			antes,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}

	Numeral211Holdem::Numeral211Holdem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) :
			Poker{
				automate,
				Limit::fixed,
				rhode_island_holdem(small_bet, big_bet, 4),
				deck::numeral211_holdem,
				{evaluator::numeral211_holdem},
				antes,
				0,
				0,
				open_pair_big_bet,
				full_blind_straddle,
				pot_limit_overbet,
			} {
	}

	State Numeral211Holdem::operator()(
			const Values& starting_stacks,
			std::size_t player_count,
			bool record
	) const {
		return Poker::operator()(starting_stacks, player_count, record);
	}

	State Numeral211Holdem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet
	) {
		return Numeral211Holdem{
			automate,
			antes,
			small_bet,
			big_bet,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
		}(starting_stacks, player_count);
	}
}
