#include <pokerkit/game.h>

#include <stdexcept>

namespace pokerkit {
	namespace {
		std::optional<std::size_t> max_bet_raise_count(Limit limit) {
			std::optional<std::size_t> c;

			if (limit == Limit::fixed)
				c = 4;

			return c;
		}

		std::vector<Street> holdem(
				std::size_t private_deal_count,
				Chip small_bet,
				Chip big_bet,
				Limit limit
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count(limit);

			return {
				{fs, 0, false, o, small_bet, c},
				{{}, 3, false, o, small_bet, c},
				{{}, 1, false, o, big_bet, c},
				{{}, 1, false, o, big_bet, c},
			};
		}

		std::vector<Street> seven_card_stud(
				bool low,
				Chip small_bet,
				Chip big_bet
		) {
			auto d = Face::down;
			auto u = Face::up;
			auto f = low ? Open::high_card : Open::low_card;
			auto o = low ? Open::low_hand : Open::high_hand;
			auto c = max_bet_raise_count(Limit::fixed);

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
				Limit limit
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count(limit);

			return {
				{fs, 0, false, o, min_bet, c},
				{{}, 0, true, o, min_bet, c},
			};
		}

		std::vector<Street> triple_draw(
				std::size_t private_deal_count,
				Chip small_bet,
				Chip big_bet,
				Limit limit
		) {
			std::vector<Face> fs(private_deal_count, Face::down);
			auto o = Open::position;
			auto c = max_bet_raise_count(limit);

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
		auto vs = value ? std::vector<Chip>(count, *value) : values;

		vs.resize(count);

		return vs;
	}

	State Poker::operator()(
			const Values& starting_stacks,
			std::size_t player_count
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
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				holdem(2, small_bet, big_bet, Limit::fixed),
				deck::standard,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
			} {
	}

	State FixedLimitTexasHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitTexasHoldem{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	NoLimitTexasHoldem::NoLimitTexasHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
	) :
			Poker{
				automate,
				Limit::no,
				holdem(2, min_bet, min_bet, Limit::no),
				deck::standard,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
			} {
	}

	State NoLimitTexasHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return NoLimitTexasHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
		}(starting_stacks, player_count);
	}

	NoLimitRoyalHoldem::NoLimitRoyalHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
	) :
			Poker{
				automate,
				Limit::no,
				holdem(2, min_bet, min_bet, Limit::no),
				deck::royal_poker,
				{evaluator::standard_high},
				antes,
				blind_straddles,
				0,
			} {
	}

	State NoLimitRoyalHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return NoLimitRoyalHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
		}(starting_stacks, player_count);
	}

	NoLimitShortDeckHoldem::NoLimitShortDeckHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
	) :
			Poker{
				automate,
				Limit::no,
				holdem(2, min_bet, min_bet, Limit::no),
				deck::short_deck_holdem,
				{evaluator::short_deck_holdem},
				antes,
				blind_straddles,
				0,
			} {
	}

	State NoLimitShortDeckHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return NoLimitShortDeckHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
		}(starting_stacks, player_count);
	}

	PotLimitOmahaHoldem::PotLimitOmahaHoldem(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
	) :
			Poker{
				automate,
				Limit::pot,
				holdem(4, min_bet, min_bet, Limit::pot),
				deck::standard,
				{evaluator::omaha},
				antes,
				blind_straddles,
				0,
			} {
	}

	State PotLimitOmahaHoldem::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return PotLimitOmahaHoldem{
			automate,
			antes,
			blind_straddles,
			min_bet,
		}(starting_stacks, player_count);
	}

	FixedLimitOmahaHoldemHighLowSplitEightOrBetter::
	FixedLimitOmahaHoldemHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				holdem(4, small_bet, big_bet, Limit::fixed),
				deck::standard,
				{
					evaluator::omaha,
					evaluator::omaha_eight_or_better_low,
				},
				antes,
				blind_straddles,
				0,
			} {
	}

	State FixedLimitOmahaHoldemHighLowSplitEightOrBetter::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitOmahaHoldemHighLowSplitEightOrBetter{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	FixedLimitSevenCardStud::FixedLimitSevenCardStud(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(false, small_bet, big_bet),
				deck::standard,
				{evaluator::standard_high},
				antes,
				0,
				bring_in,
			} {
	}

	State FixedLimitSevenCardStud::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitSevenCardStud{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	FixedLimitSevenCardStudHighLowSplitEightOrBetter::
	FixedLimitSevenCardStudHighLowSplitEightOrBetter(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(false, small_bet, big_bet),
				deck::standard,
				{
					evaluator::standard_high,
					evaluator::eight_or_better_low,
				},
				antes,
				0,
				bring_in,
			} {
	}

	State FixedLimitSevenCardStudHighLowSplitEightOrBetter::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitSevenCardStudHighLowSplitEightOrBetter{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	FixedLimitRazz::FixedLimitRazz(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				seven_card_stud(true, small_bet, big_bet),
				deck::regular,
				{evaluator::regular_low},
				antes,
				0,
				bring_in,
			} {
	}

	State FixedLimitRazz::create_state(
			bool automate,
			const Values& antes,
			Chip bring_in,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitRazz{
			automate,
			antes,
			bring_in,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	NoLimitDeuceToSevenLowballSingleDraw::
	NoLimitDeuceToSevenLowballSingleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet
	) :
			Poker{
				automate,
				Limit::no,
				single_draw(5, min_bet, Limit::no),
				deck::standard,
				{evaluator::standard_low},
				antes,
				blind_straddles,
				0,
			} {
	}

	State NoLimitDeuceToSevenLowballSingleDraw::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip min_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return NoLimitDeuceToSevenLowballSingleDraw{
			automate,
			antes,
			blind_straddles,
			min_bet,
		}(starting_stacks, player_count);
	}

	FixedLimitDeuceToSevenLowballTripleDraw::
	FixedLimitDeuceToSevenLowballTripleDraw(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				triple_draw(
					5,
					small_bet,
					big_bet,
					Limit::fixed
				),
				deck::standard,
				{evaluator::standard_low},
				antes,
				blind_straddles,
				0,
			} {
	}

	State FixedLimitDeuceToSevenLowballTripleDraw::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitDeuceToSevenLowballTripleDraw{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	FixedLimitBadugi::FixedLimitBadugi(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet
	) :
			Poker{
				automate,
				Limit::fixed,
				triple_draw(
					4,
					small_bet,
					big_bet,
					Limit::fixed
				),
				deck::regular,
				{evaluator::badugi},
				antes,
				blind_straddles,
				0,
			} {
	}

	State FixedLimitBadugi::create_state(
			bool automate,
			const Values& antes,
			const Values& blind_straddles,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return FixedLimitBadugi{
			automate,
			antes,
			blind_straddles,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	KuhnPoker::KuhnPoker(bool automate, const Values& antes, Chip bet) :
			Poker{
				automate,
				Limit::fixed,
				kuhn_poker(bet),
				deck::kuhn_poker,
				{evaluator::kuhn_poker},
				antes,
				0,
				0,
			} {
	}

	State KuhnPoker::operator()(
			const Values& starting_stacks,
			std::size_t player_count
	) const {
		return Poker::operator()(starting_stacks, player_count);
	}

	State KuhnPoker::create_state(
			bool automate,
			const Values& antes,
			Chip bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return KuhnPoker{automate, antes, bet}(
			starting_stacks,
			player_count
		);
	}

	LeducHoldem::LeducHoldem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet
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
			} {
	}

	State LeducHoldem::operator()(
			const Values& starting_stacks,
			std::size_t player_count
	) const {
		return Poker::operator()(starting_stacks, player_count);
	}

	State LeducHoldem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return LeducHoldem{
			automate,
			antes,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	RhodeIslandHoldem::RhodeIslandHoldem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet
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
			} {
	}

	State RhodeIslandHoldem::operator()(
			const Values& starting_stacks,
			std::size_t player_count
	) const {
		return Poker::operator()(starting_stacks, player_count);
	}

	State RhodeIslandHoldem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return RhodeIslandHoldem{
			automate,
			antes,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	RoyalRhodeIslandHoldem::RoyalRhodeIslandHoldem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet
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
			} {
	}

	State RoyalRhodeIslandHoldem::operator()(
			const Values& starting_stacks,
			std::size_t player_count
	) const {
		return Poker::operator()(starting_stacks, player_count);
	}

	State RoyalRhodeIslandHoldem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return RoyalRhodeIslandHoldem{
			automate,
			antes,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}

	Numeral211Holdem::Numeral211Holdem(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet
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
			} {
	}

	State Numeral211Holdem::operator()(
			const Values& starting_stacks,
			std::size_t player_count
	) const {
		return Poker::operator()(starting_stacks, player_count);
	}

	State Numeral211Holdem::create_state(
			bool automate,
			const Values& antes,
			Chip small_bet,
			Chip big_bet,
			const Values& starting_stacks,
			std::size_t player_count
	) {
		return Numeral211Holdem{
			automate,
			antes,
			small_bet,
			big_bet,
		}(starting_stacks, player_count);
	}
}
