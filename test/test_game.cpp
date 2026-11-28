#include <pokerkit/game.h>
#include <pokerkit/hand.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <cassert>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace pokerkit;

std::vector<Mask> cards(const std::string& raw_cards) {
	std::vector<Mask> cms;

	for (auto i = 0U; i < raw_cards.size(); i += 2)
		cms.push_back(mask(to_card(raw_cards.substr(i, 2))));

	return cms;
}

void check(
		const Poker& game,
		Limit limit,
		std::size_t street_count,
		std::size_t deck_size,
		std::size_t evaluator_count,
		bool button_status,
		std::size_t max_private_card_count,
		std::size_t max_down_card_count,
		std::size_t max_up_card_count,
		std::size_t max_public_card_count,
		Chip small_bet,
		Chip big_bet,
		Chip bring_in,
		std::optional<std::size_t> max_bet_raise_count
) {
	assert(game.limit == limit);
	assert(game.streets.size() == street_count);
	assert(game.deck.size() == deck_size);
	assert(game.evaluators.size() == evaluator_count);
	assert(game.button_status() == button_status);
	assert(game.max_private_card_count() == max_private_card_count);
	assert(game.max_down_card_count() == max_down_card_count);
	assert(game.max_up_card_count() == max_up_card_count);
	assert(game.max_public_card_count() == max_public_card_count);
	assert(game.small_bet() == small_bet);
	assert(game.big_bet() == big_bet);
	assert(game.bring_in == bring_in);

	for (const auto& s : game.streets)
		assert(s.max_bet_raise_count == max_bet_raise_count);
}

template<typename Game>
void play(const Game& game, std::size_t player_count) {
	std::mt19937_64 rng{player_count};
	std::set<Mask> hole_card_masks;

	for (auto h = 0; h < 100; ++h) {
		auto s = game(100, player_count, rng);

		hole_card_masks.insert(s.private_card_mask(0));

		while (s.status()) {
			auto r = rng() % 100;

			if (s.query_draw()) {
				auto m = s.private_card_mask(*s.actor());
				std::vector<Mask> cms;

				for (auto cm : bits(m))
					if (rng() % 2)
						cms.push_back(cm);

				s.apply_draw(cms);
			} else if (s.query_bring_in() && r < 50)
				s.apply_bring_in();
			else if (s.call_amount() > Chip{} && r < 10)
				s.apply_fold();
			else if (s.query_call() && r < 70)
				s.apply_call();
			else if (s.query_raise_to() && r < 85)
				s.apply_raise_to();
			else if (s.query_raise_to())
				s.apply_raise_to(s.max_raise_to());
			else if (s.query_call())
				s.apply_call();
			else
				s.apply_bring_in();
		}

		Payoff sum{};

		for (auto p : s.payoffs())
			sum += p;

		assert(sum == 0);
	}

	assert(hole_card_masks.size() > 1);
}

void test_values() {
	assert((Values(5)(3) == std::vector<Chip>{5, 5, 5}));
	assert((Values{5}(3) == std::vector<Chip>{5, 0, 0}));
	assert((Values{1, 2}(4) == std::vector<Chip>{1, 2, 0, 0}));
	assert((Values{1, 2, 3}(2) == std::vector<Chip>{1, 2}));
	assert((Values{}(2) == std::vector<Chip>{0, 0}));

	std::vector<Chip> vs{4, 4};

	assert((Values(vs)(3) == std::vector<Chip>{4, 4, 0}));
}

void test_poker() {
	Poker p{
		false,
		Limit::no,
		{{{Face::down, Face::down}, 5, false, Open::position, 2, {}}},
		deck::standard,
		{evaluator::standard_high},
		0,
		{1, 2},
		0,
		false,
		true,
		false,
	};
	auto s = p(100, 3);

	assert(s.player_count() == 3);
	assert((s.bets() == std::vector<Chip>{1, 2, 0}));
	assert((s.stacks() == std::vector<Chip>{99, 98, 100}));
	assert(!s.open_pair_big_bet() && s.full_blind_straddle());
	assert(!s.pot_limit_overbet());
	check(p, Limit::no, 1, 52, 1, true, 2, 2, 0, 5, 2, 2, 0, {});
	assert(p.min_bet() == 2);

	FixedLimitTexasHoldem f{false, 0, {1, 2}, 2, 4, true, false, true};

	s = f(100, 2);

	assert(s.open_pair_big_bet() && !s.full_blind_straddle());
	assert(s.pot_limit_overbet());

	s = PotLimitOmahaHoldem::create_state(
		false,
		0,
		{1, 2},
		2,
		100,
		2,
		false,
		false,
		true
	);

	assert(s.pot_limit_overbet());

	try {
		f.min_bet();
		assert(false);
	} catch (const std::logic_error&) {
	}
}

void test_games() {
	check(
		FixedLimitTexasHoldem{false, 0, {1, 2}, 2, 4},
		Limit::fixed, 4, 52, 1, true, 2, 2, 0, 5, 2, 4, 0, 5
	);
	check(
		HeadsUpFixedLimitTexasHoldem{false, 0, {1, 2}, 2, 4},
		Limit::fixed, 4, 52, 1, true, 2, 2, 0, 5, 2, 4, 0, {}
	);
	check(
		NoLimitTexasHoldem{false, 0, {1, 2}, 2},
		Limit::no, 4, 52, 1, true, 2, 2, 0, 5, 2, 2, 0, {}
	);
	check(
		NoLimitRoyalHoldem{false, 0, {1, 2}, 2},
		Limit::no, 4, 20, 1, true, 2, 2, 0, 5, 2, 2, 0, {}
	);
	check(
		NoLimitShortDeckHoldem{false, 1, {0, 2}, 2},
		Limit::no, 4, 36, 1, true, 2, 2, 0, 5, 2, 2, 0, {}
	);
	check(
		PotLimitOmahaHoldem{false, 0, {1, 2}, 2},
		Limit::pot, 4, 52, 1, true, 4, 4, 0, 5, 2, 2, 0, {}
	);
	check(
		FixedLimitOmahaHoldemHighLowSplitEightOrBetter{
			false,
			0,
			{1, 2},
			2,
			4,
		},
		Limit::fixed, 4, 52, 2, true, 4, 4, 0, 5, 2, 4, 0, 5
	);
	check(
		PotLimitOmahaHoldemHighLowSplitEightOrBetter{
			false,
			0,
			{1, 2},
			2,
		},
		Limit::pot, 4, 52, 2, true, 4, 4, 0, 5, 2, 2, 0, {}
	);
	check(
		PotLimitBigOHoldemHighLowSplitEightOrBetter{
			false,
			0,
			{1, 2},
			2,
		},
		Limit::pot, 4, 52, 2, true, 5, 5, 0, 5, 2, 2, 0, {}
	);
	check(
		NoLimitTexasHoldemBombPot{false, 2, 2},
		Limit::no, 3, 52, 1, true, 2, 2, 0, 5, 2, 2, 0, {}
	);
	check(
		PotLimitOmahaHoldemBombPot{false, 2, 2},
		Limit::pot, 3, 52, 1, true, 4, 4, 0, 5, 2, 2, 0, {}
	);
	check(
		PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot{
			false,
			2,
			2,
		},
		Limit::pot, 3, 52, 2, true, 4, 4, 0, 5, 2, 2, 0, {}
	);
	check(
		PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot{false, 2, 2},
		Limit::pot, 3, 52, 2, true, 5, 5, 0, 5, 2, 2, 0, {}
	);
	check(
		FixedLimitSevenCardStud{false, 1, 1, 2, 4},
		Limit::fixed, 5, 52, 1, false, 7, 3, 4, 0, 2, 4, 1, 5
	);
	check(
		FixedLimitSevenCardStudHighLowSplitEightOrBetter{
			false,
			1,
			1,
			2,
			4,
		},
		Limit::fixed, 5, 52, 2, false, 7, 3, 4, 0, 2, 4, 1, 5
	);
	check(
		FixedLimitSevenCardStudHighLowSplitRegular{false, 1, 1, 2, 4},
		Limit::fixed, 5, 52, 2, false, 7, 3, 4, 0, 2, 4, 1, 5
	);
	check(
		FixedLimitRazz{false, 1, 1, 2, 4},
		Limit::fixed, 5, 52, 1, false, 7, 3, 4, 0, 2, 4, 1, 5
	);
	check(
		NoLimitDeuceToSevenLowballSingleDraw{false, 0, {1, 2}, 2},
		Limit::no, 2, 52, 1, true, 5, 5, 0, 0, 2, 2, 0, {}
	);
	check(
		NoLimitFiveCardSingleDraw{false, 0, {1, 2}, 2},
		Limit::no, 2, 52, 1, true, 5, 5, 0, 0, 2, 2, 0, {}
	);
	check(
		FixedLimitDeuceToSevenLowballTripleDraw{false, 0, {1, 2}, 2, 4},
		Limit::fixed, 4, 52, 1, true, 5, 5, 0, 0, 2, 4, 0, 5
	);
	check(
		FixedLimitAceToFiveLowballTripleDraw{false, 0, {1, 2}, 2, 4},
		Limit::fixed, 4, 52, 1, true, 5, 5, 0, 0, 2, 4, 0, 5
	);
	check(
		FixedLimitBadugi{false, 0, {1, 2}, 2, 4},
		Limit::fixed, 4, 52, 1, true, 4, 4, 0, 0, 2, 4, 0, 5
	);
	check(
		FixedLimitBadacey{false, 0, {1, 2}, 2, 4},
		Limit::fixed, 4, 52, 2, true, 5, 5, 0, 0, 2, 4, 0, 5
	);
	check(
		KuhnPoker{false},
		Limit::fixed, 1, 3, 1, true, 1, 1, 0, 0, 1, 1, 0, 1
	);
	check(
		LeducHoldem{false},
		Limit::fixed, 2, 6, 1, true, 1, 1, 0, 1, 2, 4, 0, 2
	);
	check(
		RhodeIslandHoldem{false},
		Limit::fixed, 3, 52, 1, true, 1, 1, 0, 2, 10, 20, 0, 3
	);
	check(
		RoyalRhodeIslandHoldem{false},
		Limit::fixed, 3, 20, 1, true, 1, 1, 0, 2, 10, 20, 0, 3
	);
	check(
		Numeral211Holdem{false},
		Limit::fixed, 3, 40, 1, true, 1, 1, 0, 2, 10, 20, 0, 4
	);

	auto open = [](const Poker& game) {
		return game.streets.back().open;
	};

	assert(
		open(FixedLimitSevenCardStud{false, 1, 1, 2, 4})
		== Open::high_hand_then_high_card
	);
	assert(
		open(
			FixedLimitSevenCardStudHighLowSplitEightOrBetter{
				false,
				1,
				1,
				2,
				4,
			}
		) == Open::high_hand
	);
	assert(
		open(
			FixedLimitSevenCardStudHighLowSplitRegular{
				false,
				1,
				1,
				2,
				4,
			}
		) == Open::low_hand
	);
	assert(open(FixedLimitRazz{false, 1, 1, 2, 4}) == Open::low_hand);
}

void test_no_limit_texas_holdem() {
	auto s = NoLimitTexasHoldem::create_state(
		false,
		500,
		{1000, 2000},
		2000,
		{1125600, 2000000, 553500},
		3
	);

	assert((s.antes() == std::vector<Chip>{500, 500, 500}));

	s.apply_private_deal(cards("Ac2d"));
	s.apply_private_deal(cards("5h7s"));
	s.apply_private_deal(cards("7h6h"));
	s.apply_raise_to(7000);
	s.apply_raise_to(23000);
	s.apply_fold();
	s.apply_call();
	s.apply_public_deal(cards("Jc3d5c"));
	s.apply_raise_to(35000);
	s.apply_call();
	s.apply_public_deal(cards("4h"));
	s.apply_raise_to(90000);
	s.apply_raise_to(232600);
	s.apply_raise_to(1067100);
	s.apply_call();
	s.apply_public_deal(cards("Jh"));

	assert((s.stacks() == std::vector<Chip>{572100, 1997500, 1109500}));
}

void test_fixed_limit_razz() {
	auto s = FixedLimitRazz::create_state(false, 1, 1, 2, 4, 50, 3);

	assert((s.antes() == std::vector<Chip>{1, 1, 1}));
	assert((s.starting_stacks() == std::vector<Chip>{50, 50, 50}));

	for (auto cm : cards("Ac2cKc3d4dKs5h6hAh"))
		s.apply_private_deal({cm});

	assert(s.actor() == 1);
	assert(s.bring_in_amount() == 1);
	assert(s.min_raise_to() == 2 && s.max_raise_to() == 2);
}

void test_kuhn_poker() {
	auto s = KuhnPoker{false}();

	assert((s.starting_stacks() == std::vector<Chip>{2, 2}));
	assert((s.antes() == std::vector<Chip>{1, 1}));

	s = KuhnPoker::create_state(false);
	s.apply_private_deal(cards("Js"));
	s.apply_private_deal(cards("Ks"));

	assert(s.actor() == 0 && s.query_fold());
	assert(s.min_raise_to() == 1 && s.max_raise_to() == 1);

	s.apply_raise_to();

	assert(s.actor() == 1 && s.query_fold() && !s.query_raise_to());

	s.apply_call();

	assert((s.payoffs() == std::vector<Payoff>{-2, 2}));
}

void test_leduc_holdem() {
	auto s = LeducHoldem::create_state(false);

	assert((s.starting_stacks() == std::vector<Chip>{13, 13}));

	s.apply_private_deal(cards("Js"));
	s.apply_private_deal(cards("Qh"));
	s.apply_raise_to();

	assert(s.min_raise_to() == 4);

	s.apply_raise_to();

	assert(s.call_amount() == 2 && !s.query_raise_to());

	s.apply_call();
	s.apply_public_deal(cards("Jh"));

	assert(s.min_raise_to() == 4);

	s.apply_raise_to();

	assert(s.min_raise_to() == 8);

	s.apply_call();

	assert((s.payoffs() == std::vector<Payoff>{9, -9}));
}

void test_rhode_island_holdem() {
	auto s = RhodeIslandHoldem::create_state(false);

	assert((s.starting_stacks() == std::vector<Chip>{155, 155}));
	assert((s.antes() == std::vector<Chip>{5, 5}));

	s.apply_private_deal(cards("Ks"));
	s.apply_private_deal(cards("Qd"));
	s.apply_call();
	s.apply_raise_to();
	s.apply_call();
	s.apply_public_deal(cards("2c"));

	assert(s.min_raise_to() == 20);

	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("Kh"));
	s.apply_raise_to();
	s.apply_raise_to();
	s.apply_call();

	assert((s.payoffs() == std::vector<Payoff>{55, -55}));
}

void test_numeral211_holdem() {
	auto s = Numeral211Holdem::create_state(false);

	assert((s.starting_stacks() == std::vector<Chip>{205, 205}));

	s.apply_private_deal(cards("Ac"));
	s.apply_private_deal(cards("9d"));
	s.apply_raise_to();
	s.apply_call();
	s.apply_public_deal(cards("Ts"));
	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("9h"));
	s.apply_raise_to();
	s.apply_raise_to();
	s.apply_call();

	assert((s.payoffs() == std::vector<Payoff>{55, -55}));
}

void test_heads_up_fixed_limit_texas_holdem() {
	auto s = HeadsUpFixedLimitTexasHoldem::create_state(
		false,
		0,
		{1, 2},
		2,
		4,
		1000,
		2
	);

	s.apply_private_deal(cards("AcAd"));
	s.apply_private_deal(cards("KcKd"));

	for (auto i = 0; i < 10; ++i)
		s.apply_raise_to();

	assert(s.actor() == 1 && s.call_amount() == 2);
	assert(s.min_raise_to() == 24 && s.max_raise_to() == 24);
	assert((s.bets() == std::vector<Chip>{22, 20}));
}

void test_pot_limit_omaha_holdem_high_low_split_eight_or_better() {
	auto s = PotLimitOmahaHoldemHighLowSplitEightOrBetter::create_state(
		false,
		0,
		{1, 2},
		2,
		200,
		3
	);

	s.apply_private_deal(cards("As2s9c9d"));
	s.apply_private_deal(cards("KhKdQhJs"));
	s.apply_private_deal(cards("7c7s3d4h"));
	s.apply_raise_to(7);
	s.apply_call();
	s.apply_call();

	for (auto c : {"3c4d8h", "Kc", "Ts"}) {
		s.apply_public_deal(cards(c));

		for (auto i = 0; i < 3; ++i)
			s.apply_call();
	}

	assert((s.stacks() == std::vector<Chip>{203, 204, 193}));

	s = PotLimitOmahaHoldemHighLowSplitEightOrBetter::create_state(
		false,
		0,
		{1, 2},
		2,
		100,
		2
	);
	s.apply_private_deal(cards("Ac2c9hTh"));
	s.apply_private_deal(cards("Ad2d9sTs"));
	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("3h4s5c"));
	s.apply_raise_to(3);
	s.apply_call();

	for (auto c : {"Kc", "Qd"}) {
		s.apply_public_deal(cards(c));
		s.apply_call();
		s.apply_call();
	}

	assert((s.stacks() == std::vector<Chip>{100, 100}));
}

void test_pot_limit_omaha_holdem_bomb_pot() {
	auto s = PotLimitOmahaHoldemBombPot::create_state(false, 5, 2, 100, 3);

	for (auto c : {"AcAdKcKd", "2c3c4c5c", "9h9sTsTh"})
		s.apply_private_deal(cards(c));

	assert(s.public_deal_count() == 3 && !s.actor());
	assert((s.stacks() == std::vector<Chip>{95, 95, 95}));

	s.apply_public_deal(cards("As7d2h"));

	assert(s.actor() == 0 && s.call_amount() == 0);
	assert(s.min_raise_to() == 2 && s.max_raise_to() == 15);

	s.apply_raise_to(15);

	assert(s.min_raise_to() == 30 && s.max_raise_to() == 60);
}

void test_fixed_limit_seven_card_stud() {
	auto play = [](State& s) {
		for (auto cm : cards("Ah7cAsKd7dKcQc8cQd"))
			s.apply_private_deal({cm});

		assert(s.actor() == 1 && s.bring_in_amount() == 2);

		s.apply_bring_in();
		s.apply_call();
		s.apply_call();

		for (auto cm : cards("Jd2hJc"))
			s.apply_private_deal({cm});
	};
	auto s = FixedLimitSevenCardStud::create_state(
		false,
		1,
		2,
		4,
		8,
		100,
		3
	);

	play(s);

	assert(s.actor() == 2);

	for (auto c : {"9c9d", "4h4c", "3d3s"}) {
		while (s.actor())
			if (s.actor() == 1)
				s.apply_fold();
			else
				s.apply_call();

		for (auto cm : cards(c))
			s.apply_private_deal({cm});
	}

	s.apply_call();
	s.apply_call();

	assert((s.stacks() == std::vector<Chip>{101, 97, 102}));

	s = FixedLimitSevenCardStudHighLowSplitEightOrBetter::create_state(
		false,
		1,
		2,
		4,
		8,
		100,
		3
	);
	play(s);

	assert(s.actor() == 0);
}

void test_automation() {
	play(FixedLimitTexasHoldem{true, 0, {1, 2}, 2, 4}, 6);
	play(HeadsUpFixedLimitTexasHoldem{true, 0, {1, 2}, 2, 4}, 2);
	play(NoLimitTexasHoldem{true, 0, {1, 2}, 2}, 6);
	play(NoLimitRoyalHoldem{true, 0, {1, 2}, 2}, 4);
	play(NoLimitShortDeckHoldem{true, 1, {0, 2}, 2}, 6);
	play(PotLimitOmahaHoldem{true, 0, {1, 2}, 2}, 6);
	play(
		FixedLimitOmahaHoldemHighLowSplitEightOrBetter{
			true,
			0,
			{1, 2},
			2,
			4,
		},
		6
	);
	play(
		PotLimitOmahaHoldemHighLowSplitEightOrBetter{
			true,
			0,
			{1, 2},
			2,
		},
		6
	);
	play(
		PotLimitBigOHoldemHighLowSplitEightOrBetter{
			true,
			0,
			{1, 2},
			2,
		},
		6
	);
	play(NoLimitTexasHoldemBombPot{true, 2, 2}, 6);
	play(PotLimitOmahaHoldemBombPot{true, 2, 2}, 6);
	play(
		PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot{
			true,
			2,
			2,
		},
		6
	);
	play(PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot{true, 2, 2}, 6);
	play(FixedLimitSevenCardStud{true, 1, 1, 2, 4}, 8);
	play(
		FixedLimitSevenCardStudHighLowSplitEightOrBetter{
			true,
			1,
			1,
			2,
			4,
		},
		8
	);
	play(FixedLimitSevenCardStudHighLowSplitRegular{true, 1, 1, 2, 4}, 8);
	play(FixedLimitRazz{true, 1, 1, 2, 4}, 8);
	play(NoLimitDeuceToSevenLowballSingleDraw{true, 0, {1, 2}, 2}, 6);
	play(NoLimitFiveCardSingleDraw{true, 0, {1, 2}, 2}, 6);
	play(FixedLimitDeuceToSevenLowballTripleDraw{true, 0, {1, 2}, 2, 4}, 6);
	play(FixedLimitAceToFiveLowballTripleDraw{true, 0, {1, 2}, 2, 4}, 6);
	play(FixedLimitBadugi{true, 0, {1, 2}, 2, 4}, 6);
	play(FixedLimitBadacey{true, 0, {1, 2}, 2, 4}, 6);
	play(KuhnPoker{true}, 2);
	play(LeducHoldem{true}, 2);
	play(RhodeIslandHoldem{true}, 2);
	play(RoyalRhodeIslandHoldem{true}, 2);
	play(Numeral211Holdem{true}, 2);
}

int main() {
	test_values();
	test_poker();
	test_games();
	test_no_limit_texas_holdem();
	test_fixed_limit_razz();
	test_kuhn_poker();
	test_leduc_holdem();
	test_rhode_island_holdem();
	test_numeral211_holdem();
	test_heads_up_fixed_limit_texas_holdem();
	test_pot_limit_omaha_holdem_high_low_split_eight_or_better();
	test_pot_limit_omaha_holdem_bomb_pot();
	test_fixed_limit_seven_card_stud();
	test_automation();

	return 0;
}
