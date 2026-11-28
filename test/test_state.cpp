#include <pokerkit/hand.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <cassert>
#include <optional>
#include <random>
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

std::vector<Street> holdem(
		std::size_t hole_card_count,
		Chip small_bet,
		Chip big_bet,
		std::optional<std::size_t> max_bet_raise_count
) {
	std::vector<Face> fs(hole_card_count, Face::down);

	return {
		{fs, 0, false, Open::position, small_bet, max_bet_raise_count},
		{{}, 3, false, Open::position, small_bet, max_bet_raise_count},
		{{}, 1, false, Open::position, big_bet, max_bet_raise_count},
		{{}, 1, false, Open::position, big_bet, max_bet_raise_count},
	};
}

std::vector<Street> stud(
		bool low,
		Chip small_bet,
		Chip big_bet,
		std::optional<std::size_t> max_bet_raise_count
) {
	auto f = low ? Open::high_card : Open::low_card;
	auto o = low ? Open::low_hand : Open::high_hand;
	auto u = Face::up;
	auto d = Face::down;

	return {
		{{d, d, u}, 0, false, f, small_bet, max_bet_raise_count},
		{{u}, 0, false, o, small_bet, max_bet_raise_count},
		{{u}, 0, false, o, big_bet, max_bet_raise_count},
		{{u}, 0, false, o, big_bet, max_bet_raise_count},
		{{d}, 0, false, o, big_bet, max_bet_raise_count},
	};
}

std::vector<Street> triple_draw(
		std::size_t hole_card_count,
		Chip small_bet,
		Chip big_bet
) {
	std::vector<Face> fs(hole_card_count, Face::down);

	return {
		{fs, 0, false, Open::position, small_bet, 5},
		{{}, 0, true, Open::position, small_bet, 5},
		{{}, 0, true, Open::position, big_bet, 5},
		{{}, 0, true, Open::position, big_bet, 5},
	};
}

void check(
		const State& state,
		std::optional<std::size_t> actor,
		bool fold,
		std::optional<Chip> call_amount,
		std::optional<Chip> bring_in_amount,
		std::optional<Chip> min_raise_to,
		std::optional<Chip> max_raise_to
) {
	assert(state.actor() == actor);
	assert(state.query_fold() == fold);
	assert(state.query_call() == call_amount.has_value());
	assert(state.call_amount() == call_amount);
	assert(state.query_bring_in() == bring_in_amount.has_value());
	assert(state.bring_in_amount() == bring_in_amount);
	assert(state.query_raise_to() == min_raise_to.has_value());
	assert(state.min_raise_to() == min_raise_to);
	assert(state.max_raise_to() == max_raise_to);
}

template<typename F>
void assert_transgression(F f) {
	try {
		f();
	} catch (const Transgression&) {
		return;
	}

	assert(false);
}

template<typename F>
void assert_invalid(F f) {
	try {
		f();
	} catch (const std::invalid_argument&) {
		return;
	}

	assert(false);
}

void test_no_limit_texas_holdem() {
	// Dwan vs. Ivey vs. Antonius (the PokerKit README hand).
	State s{
		Limit::no,
		holdem(2, 2000, 2000, {}),
		deck::standard,
		{evaluator::standard_high},
		{500, 500, 500},
		{1000, 2000},
		0,
		{1125600, 2000000, 553500},
		false,
	};

	assert(s.status());
	assert(s.street_index() == 0);
	assert((s.bets() == std::vector<Chip>{1000, 2000, 0}));
	assert(s.pot() == 4500);
	assert(s.dealee() == 0);
	assert(!s.actor());

	s.apply_private_deal(cards("Ac2d"));

	assert(s.dealee() == 1);

	s.apply_private_deal(cards("5h7s"));
	s.apply_private_deal(cards("7h6h"));

	assert(!s.dealee());
	check(s, 2, true, 2000, {}, 4000, 553000);

	s.apply_raise_to(7000);
	s.apply_raise_to(23000);
	s.apply_fold();
	s.apply_call();

	assert(s.street_index() == 1);
	assert(s.public_deal_count() == 3);
	assert(!s.actor());

	s.apply_public_deal(cards("Jc3d5c"));
	s.apply_raise_to(35000);
	s.apply_call();
	s.apply_public_deal(cards("4h"));
	s.apply_raise_to(90000);
	s.apply_raise_to(232600);
	s.apply_raise_to(1067100);
	s.apply_call();

	assert(s.public_deal_count() == 1);

	s.apply_public_deal(cards("Jh"));

	assert(!s.status());
	assert(!s.street_index());
	assert(!s.actor() && !s.dealee());
	assert((s.stacks() == std::vector<Chip>{572100, 1997500, 1109500}));
	assert((s.payoffs() == std::vector<Payoff>{-553500, -2500, 556000}));
	assert(s.pot() == 0);
}

void test_heads_up() {
	State s{
		Limit::no,
		holdem(2, 2, 2, {}),
		deck::standard,
		{evaluator::standard_high},
		{},
		{1, 2},
		0,
		{100, 100},
		false,
	};

	assert(s.bet(0) == 2 && s.bet(1) == 1);
	assert(s.stack(0) == 98 && s.stack(1) == 99);

	for (auto c : cards("AcKcAdKd")) {
		auto d = *s.dealee();

		s.apply_private_deal({c});

		assert(s.private_card_mask(d) & c);
	}

	assert(s.private_card_mask(0) == to_card_mask("AcAd"));
	check(s, 1, true, 1, {}, 4, 100);

	s.apply_call();

	check(s, 0, true, 0, {}, 4, 100);

	s.apply_call();
	s.apply_public_deal(cards("2h7s9d"));

	check(s, 0, true, 0, {}, 2, 98);

	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("Jh"));
	s.apply_call();
	s.apply_raise_to(10);
	s.apply_call();
	s.apply_public_deal(cards("Qs"));

	assert(s.hand(0) > s.hand(1));

	s.apply_call();
	s.apply_call();

	assert((s.payoffs() == std::vector<Payoff>{12, -12}));
}

void test_short_all_in() {
	State s{
		Limit::no,
		holdem(2, 2, 2, {}),
		deck::standard,
		{evaluator::standard_high},
		{},
		{1, 2},
		0,
		{100, 100, 100, 13},
		false,
	};

	for (auto c : {"AcAd", "KcKd", "QcQd", "JcJd"})
		s.apply_private_deal(cards(c));

	check(s, 2, true, 2, {}, 4, 100);
	s.apply_raise_to(10);
	check(s, 3, true, 10, {}, 13, 13);
	s.apply_raise_to(13);
	check(s, 0, true, 12, {}, 21, 100);
	s.apply_call();
	check(s, 1, true, 11, {}, 21, 100);
	s.apply_call();
	check(s, 2, true, 3, {}, {}, {});
	s.apply_call();
	s.apply_public_deal(cards("2h7s9d"));
	check(s, 0, true, 0, {}, 2, 87);
	s.apply_raise_to(20);
	check(s, 1, true, 20, {}, 40, 87);
	s.apply_raise_to(87);
	check(s, 2, true, 87, {}, {}, {});
	s.apply_call();
	check(s, 0, true, 67, {}, {}, {});
	s.apply_fold();

	assert(s.muck_card_mask() == to_card_mask("AcAd"));
	assert(!s.private_card_mask(0) && !s.status(0));

	s.apply_public_deal(cards("3h"));
	s.apply_public_deal(cards("4s"));

	assert((s.stacks() == std::vector<Chip>{67, 246, 0, 0}));
}

void test_pot_limit_omaha_holdem() {
	State s{
		Limit::pot,
		holdem(4, 2, 2, {}),
		deck::standard,
		{evaluator::omaha},
		{},
		{1, 2},
		0,
		{200, 200, 200},
		false,
	};

	for (auto c : {"AcAdKcKd", "2c3c4c5c", "9h9sTsTh"})
		s.apply_private_deal(cards(c));

	check(s, 2, true, 2, {}, 4, 7);
	s.apply_raise_to(7);
	check(s, 0, true, 6, {}, 12, 23);
	s.apply_raise_to(23);
	check(s, 1, true, 21, {}, 39, 76);
	s.apply_call();
	check(s, 2, true, 16, {}, 39, 92);
	s.apply_call();
	s.apply_public_deal(cards("As7d2h"));
	check(s, 0, true, 0, {}, 2, 69);
	s.apply_call();
	check(s, 1, true, 0, {}, 2, 69);
	s.apply_raise_to(40);
	check(s, 2, true, 40, {}, 80, 177);

	assert(s.verify_raise_to() == 80);
	assert(!s.query_raise_to(79) && !s.query_raise_to(178));
	assert(s.query_raise_to(177));
}

void test_fixed_limit_texas_holdem() {
	State s{
		Limit::fixed,
		holdem(2, 2, 4, 5),
		deck::standard,
		{evaluator::standard_high},
		{},
		{1, 2},
		0,
		{100, 100, 100, 100},
		false,
	};

	for (auto c : {"AcAd", "KcKd", "QcQd", "JcJd"})
		s.apply_private_deal(cards(c));

	check(s, 2, true, 2, {}, 4, 4);
	s.apply_raise_to();
	check(s, 3, true, 4, {}, 6, 6);
	s.apply_raise_to();
	check(s, 0, true, 5, {}, 8, 8);
	s.apply_raise_to();
	check(s, 1, true, 6, {}, 10, 10);
	s.apply_raise_to();
	check(s, 2, true, 6, {}, {}, {});

	for (auto i = 0; i < 3; ++i)
		s.apply_call();

	s.apply_public_deal(cards("2h7s9d"));
	check(s, 0, true, 0, {}, 2, 2);

	for (auto i = 0; i < 5; ++i)
		s.apply_raise_to();

	check(s, 1, true, 6, {}, {}, {});
}

void test_seven_card_stud() {
	State s{
		Limit::fixed,
		stud(false, 4, 8, 5),
		deck::standard,
		{evaluator::standard_high},
		{1, 1, 1},
		{},
		2,
		{100, 100, 100},
		false,
	};

	assert(s.pot() == 3);

	for (auto c : cards("AcKcKd7c8c2c7s8s2s"))
		s.apply_private_deal({c});

	assert(s.up_card_mask(0) == to_card_mask("7s"));
	assert(s.private_card_mask(0) == to_card_mask("Ac7c7s"));

	// The lowest up card (deuce of spades) brings it in.
	check(s, 2, false, {}, 2, 4, 4);

	s.apply_bring_in();

	check(s, 0, true, 2, {}, 4, 4);
	s.apply_raise_to();
	check(s, 1, true, 4, {}, 8, 8);
	s.apply_raise_to();
	check(s, 2, true, 6, {}, 12, 12);
	s.apply_call();
	check(s, 0, true, 4, {}, 12, 12);
	s.apply_call();

	for (auto c : cards("Kh3cAs"))
		s.apply_private_deal({c});

	check(s, 2, true, 0, {}, 4, 4);
}

void test_razz() {
	State s{
		Limit::fixed,
		stud(true, 2, 4, 5),
		deck::regular,
		{evaluator::regular_low},
		{1, 1, 1},
		{},
		1,
		{50, 50, 50},
		false,
	};

	for (auto c : cards("Ac2cKc3d4dKs5h6hAh"))
		s.apply_private_deal({c});

	check(s, 1, false, {}, 1, 2, 2);
	s.apply_raise_to();
	check(s, 2, true, 2, {}, 4, 4);
	s.apply_call();
	check(s, 0, true, 2, {}, 4, 4);
	s.apply_call();

	for (auto c : cards("9c2s7d"))
		s.apply_private_deal({c});

	check(s, 1, true, 0, {}, 2, 2);
}

void test_omaha_hi_lo() {
	State s{
		Limit::fixed,
		holdem(4, 2, 4, 5),
		deck::standard,
		{evaluator::omaha, evaluator::omaha_eight_or_better_low},
		{},
		{1, 2},
		0,
		{7, 50, 50},
		false,
	};

	for (auto c : {"AhAs2d3d", "KhKsQhQs", "AcKd7h8h"})
		s.apply_private_deal(cards(c));

	s.apply_raise_to(4);
	s.apply_raise_to(6);
	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("4c5c6s"));
	s.apply_call();
	s.apply_raise_to(2);
	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("Jd"));
	s.apply_call();
	s.apply_call();
	s.apply_public_deal(cards("Td"));
	s.apply_raise_to(4);
	s.apply_call();

	assert(!s.status());
	assert((s.stacks() == std::vector<Chip>{10, 38, 59}));
}

void test_deuce_to_seven_lowball_triple_draw() {
	State s{
		Limit::fixed,
		triple_draw(5, 2, 4),
		deck::standard,
		{evaluator::standard_low},
		{},
		{1, 2},
		0,
		{100, 100, 100},
		false,
	};

	for (auto c : {"2c3c4c5d7d", "KhKsQhQsJd", "8c8d9c9dTs"})
		s.apply_private_deal(cards(c));

	s.apply_call();
	s.apply_call();
	s.apply_call();

	assert(s.street_index() == 1);
	assert(s.actor() == 0 && s.query_draw());
	assert(!s.query_call());
	assert(!s.query_draw(cards("Kh")));
	assert(!s.query_draw(cards("7d7d")));

	s.apply_draw(cards("7d"));

	assert(!s.actor() && s.dealee() == 0);
	assert(!s.query_draw());
	assert(s.muck_card_mask() == to_card_mask("7d"));

	s.apply_private_deal(cards("6h"));

	assert(s.private_card_mask(0) == to_card_mask("2c3c4c5d6h"));
	assert(s.actor() == 1);

	s.apply_draw();

	assert(s.actor() == 2);

	s.apply_draw(cards("8c9d"));
	s.apply_private_deal();

	assert(s.dealee() == 2);

	s.apply_private_deal();

	assert(std::popcount(s.private_card_mask(2)) == 5);
	assert(!s.query_draw());
	check(s, 0, true, 0, {}, 2, 2);

	s.apply_call();
	s.apply_raise_to();
	s.apply_fold();
	s.apply_fold();

	assert((s.payoffs() == std::vector<Payoff>{-2, 4, -2}));
}

void test_kuhn_poker() {
	State s{
		Limit::fixed,
		{{{Face::down}, 0, false, Open::position, 1, 1}},
		deck::kuhn_poker,
		{evaluator::kuhn_poker},
		{1, 1},
		{},
		0,
		{2, 2},
		false,
	};

	s.apply_private_deal(cards("Js"));
	s.apply_private_deal(cards("Ks"));

	check(s, 0, true, 0, {}, 1, 1);
	s.apply_call();
	check(s, 1, true, 0, {}, 1, 1);
	s.apply_raise_to();
	check(s, 0, true, 1, {}, {}, {});

	auto t = s;

	t.apply_fold();
	s.apply_call();

	assert((t.payoffs() == std::vector<Payoff>{-1, 1}));
	assert((s.payoffs() == std::vector<Payoff>{-2, 2}));
}

void test_community_card() {
	auto deck = deck::standard;

	std::ranges::shuffle(deck, std::mt19937_64{0});

	State s{
		Limit::fixed,
		stud(false, 2, 4, 5),
		deck,
		{evaluator::standard_high},
		std::vector<Chip>(8, 1),
		{},
		1,
		std::vector<Chip>(8, 1000),
		true,
	};

	while (s.status()) {
		if (s.query_bring_in())
			s.apply_bring_in();
		else
			s.apply_call();
	}

	assert(std::popcount(s.public_card_mask()) == 1);

	for (auto i = 0U; i < s.player_count(); ++i) {
		assert(std::popcount(s.private_card_mask(i)) == 6);
		assert(std::popcount(s.up_card_mask(i)) == 4);
	}

	auto ps = s.payoffs();
	Payoff sum{};

	for (auto p : ps)
		sum += p;

	assert(sum == 0);
}

void test_automation() {
	std::mt19937_64 rng{1};
	std::vector<std::vector<Street>> streets{
		holdem(2, 2, 2, {}),
		holdem(4, 2, 2, {}),
		holdem(2, 2, 4, 5),
		stud(false, 2, 4, 5),
		triple_draw(5, 2, 4),
	};
	std::vector<Limit> limits{
		Limit::no, Limit::pot, Limit::fixed, Limit::fixed, Limit::pot,
	};
	std::vector<std::vector<Evaluator>> evaluators{
		{evaluator::standard_high},
		{evaluator::omaha, evaluator::omaha_eight_or_better_low},
		{evaluator::standard_high},
		{evaluator::standard_high, evaluator::eight_or_better_low},
		{evaluator::standard_low},
	};

	for (auto h = 0; h < 2000; ++h) {
		auto v = h % streets.size();
		auto n = 2 + rng() % 5;
		std::vector<Chip> stacks(n);

		for (auto& c : stacks)
			c = 1 + rng() % 120;

		auto deck = deck::standard;

		std::ranges::shuffle(deck, rng);

		auto stud = v == 3;
		State s{
			limits[v],
			streets[v],
			deck,
			evaluators[v],
			std::vector<Chip>(n, 1),
			stud ? std::vector<Chip>{} : std::vector<Chip>{1, 2},
			Chip{stud},
			stacks,
			true,
		};
		Chip chips{};

		for (auto c : stacks)
			chips += c;

		while (s.status()) {
			assert(!s.dealee() && !s.public_deal_count());

			Chip total = s.pot();
			auto ms = s.public_card_mask();
			auto count = std::popcount(ms);

			for (auto i = 0U; i < n; ++i) {
				total += s.stack(i);
				ms |= s.private_card_mask(i);
				count += std::popcount(s.private_card_mask(i));
			}

			assert(total == chips);
			assert(std::popcount(ms) == count);
			auto ds = s.deck_card_mask();
			auto mucks = s.muck_card_mask();

			assert(!(ms & (ds | mucks)) && !(ds & mucks));

			auto r = rng() % 100;

			if (s.query_draw()) {
				// Discard everything to run through the deck.
				auto i = *s.actor();
				auto m = s.private_card_mask(i);
				std::vector<Mask> ds;

				for (auto b : bits(m))
					if (rng() % 3)
						ds.push_back(b);

				s.apply_draw(ds);
			} else if (s.query_bring_in() && r < 50)
				s.apply_bring_in();
			else if (r < 15 && s.call_amount() > Chip{})
				s.apply_fold();
			else if (r < 70 && s.query_call())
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
		assert(s.pot() == 0);
	}
}

void test_transgressions() {
	State s{
		Limit::no,
		holdem(2, 2, 2, {}),
		deck::standard,
		{evaluator::standard_high},
		{},
		{1, 2},
		0,
		{100, 100, 100},
		false,
	};

	assert(!s.query_fold() && !s.query_call() && !s.query_raise_to());
	assert_transgression([&] { s.apply_call(); });
	assert_transgression([&] { s.apply_public_deal(cards("2c3c4c")); });
	assert_transgression([&] { s.apply_private_deal({0}); });
	assert_transgression([&] { s.apply_private_deal({3}); });
	assert_transgression([&] { s.apply_private_deal(cards("AcAc")); });
	assert_transgression([&] { s.apply_private_deal(cards("AcKcQc")); });

	s.apply_private_deal(cards("AcKc"));

	assert_transgression([&] { s.apply_private_deal(cards("Ac")); });

	s.apply_private_deal(cards("AdKd"));
	s.apply_private_deal(cards("AhKh"));

	assert_transgression([&] { s.apply_private_deal(cards("2c")); });
	assert_transgression([&] { s.apply_draw(); });
	assert_transgression([&] { s.apply_bring_in(); });
	assert_transgression([&] { s.apply_raise_to(3); });
	assert_transgression([&] { s.apply_raise_to(101); });

	s.apply_call();
	s.apply_call();

	assert(s.query_fold());

	s.apply_raise_to(100);
	s.apply_fold();
	s.apply_fold();

	assert(!s.status());
	assert((s.payoffs() == std::vector<Payoff>{-2, 4, -2}));
	assert_transgression([&] { s.apply_call(); });
	assert_transgression([&] { s.apply_public_deal(); });

	auto make = [](
			const std::vector<Street>& streets,
			const std::vector<Mask>& deck,
			const std::vector<Chip>& blinds,
			Chip bring_in,
			const std::vector<Chip>& stacks
	) {
		State{
			Limit::no,
			streets,
			deck,
			{evaluator::standard_high},
			{},
			blinds,
			bring_in,
			stacks,
			false,
		};
	};
	auto hs = holdem(2, 2, 2, {});

	make(hs, deck::standard, {1, 2}, 0, {1, 1});
	assert_invalid([&] { make(hs, deck::standard, {1, 2}, 0, {1}); });
	assert_invalid([&] { make(hs, deck::standard, {1, 2}, 0, {1, 0}); });
	assert_invalid([&] { make(hs, deck::standard, {1, 2, 3}, 0, {1, 1}); });
	assert_invalid([&] { make(hs, deck::standard, {1, 2}, 1, {1, 1}); });
	assert_invalid([&] { make(hs, deck::standard, {}, 2, {1, 1}); });
	assert_invalid([&] { make({}, deck::standard, {1, 2}, 0, {1, 1}); });
	assert_invalid([&] { make(hs, cards("AcAc"), {1, 2}, 0, {1, 1}); });
	assert_invalid([&] { make(hs, {3}, {1, 2}, 0, {1, 1}); });
	assert_invalid([&] {
		make(
			{{{Face::down}, 0, true, Open::position, 2, {}}},
			deck::standard,
			{1, 2},
			0,
			{1, 1}
		);
	});
	assert_invalid([&] {
		make(
			{{{Face::down}, 0, false, Open::position, 0, {}}},
			deck::standard,
			{1, 2},
			0,
			{1, 1}
		);
	});
}

void test_open_pair_big_bet() {
	State s{
		Limit::fixed,
		stud(false, 2, 4, 5),
		deck::standard,
		{evaluator::standard_high},
		{1, 1, 1},
		{},
		1,
		{50, 50, 50},
		false,
		true,
	};

	for (auto c : cards("AcKcQdAdKdJd7s7h2s"))
		s.apply_private_deal({c});

	check(s, 2, false, {}, 1, 2, 2);
	s.apply_bring_in();
	s.apply_call();
	s.apply_call();

	for (auto c : cards("7d3c9h"))
		s.apply_private_deal({c});

	check(s, 0, true, 0, {}, 2, 4);
	assert(!s.query_raise_to(3));
	s.apply_raise_to(4);
	check(s, 1, true, 4, {}, 8, 8);
	s.apply_raise_to();
	check(s, 2, true, 8, {}, 12, 12);
}

void test_full_blind_straddle() {
	State s{
		Limit::no,
		holdem(2, 2, 2, {}),
		deck::standard,
		{evaluator::standard_high},
		{},
		{1, 2},
		0,
		{100, 1, 100},
		false,
		false,
		true,
	};

	for (auto c : {"AcAd", "KcKd", "QcQd"})
		s.apply_private_deal(cards(c));

	check(s, 2, true, 2, {}, 4, 100);
	s.apply_call();
	check(s, 0, true, 1, {}, 4, 100);
	s.apply_call();
	s.apply_public_deal(cards("2h7s9d"));
	check(s, 0, true, 0, {}, 2, 98);
}

void test_pot_limit_overbet() {
	State s{
		Limit::pot,
		holdem(4, 2, 2, {}),
		deck::standard,
		{evaluator::omaha},
		{},
		{1, 2},
		0,
		{200, 200, 200},
		false,
		false,
		false,
		true,
	};

	for (auto c : {"AcAdKcKd", "2c3c4c5c", "9h9sTsTh"})
		s.apply_private_deal(cards(c));

	check(s, 2, true, 2, {}, 4, 200);
}

void test_short_bring_in() {
	State s{
		Limit::fixed,
		stud(false, 4, 8, 5),
		deck::standard,
		{evaluator::standard_high},
		{1, 1, 1},
		{},
		2,
		{50, 2, 50},
		false,
	};

	for (auto c : cards("AcKcQdAdKdJd7s2s8h"))
		s.apply_private_deal({c});

	check(s, 1, false, {}, 1, {}, {});
	s.apply_bring_in();
	check(s, 2, true, 2, {}, 4, 4);
	s.apply_call();
	check(s, 0, true, 2, {}, 4, 4);
	s.apply_raise_to();
	check(s, 2, true, 2, {}, 8, 8);
	assert((s.bets() == std::vector<Chip>{4, 1, 2}));
}

void test_nonstandard_folds() {
	auto make = [](
			const std::vector<Chip>& blinds,
			const std::vector<Chip>& stacks
	) {
		State s{
			Limit::no,
			holdem(2, blinds[1], blinds[1], {}),
			deck::standard,
			{evaluator::standard_high},
			{},
			blinds,
			0,
			stacks,
			false,
		};

		for (auto c : {"AcAd", "KcKd", "QcQd"})
			s.apply_private_deal(cards(c));

		return s;
	};
	auto s = make({1, 2, 4}, {1, 200, 200});

	check(s, 1, true, 2, {}, 6, 200);
	s.apply_fold();
	check(s, 2, true, 0, {}, {}, {});
	s.apply_fold();

	assert(!s.status() && s.pot() == 0);
	assert((s.stacks() == std::vector<Chip>{3, 198, 198}));

	s = make({1, 2}, {100, 100, 30});
	s.apply_raise_to(30);
	s.apply_raise_to(60);
	s.apply_call();
	s.apply_public_deal(cards("2h7s9d"));
	check(s, 0, true, 0, {}, 2, 40);
	s.apply_fold();
	check(s, 1, true, 0, {}, {}, {});
	s.apply_fold();

	assert((s.stacks() == std::vector<Chip>{40, 40, 90}));

	s = make({2, 4}, {3, 13, 119});
	s.apply_fold();
	check(s, 0, true, 1, {}, {}, {});
	s.apply_call();
	check(s, 1, true, 0, {}, {}, {});
	s.apply_fold();

	assert((s.stacks() == std::vector<Chip>{6, 10, 119}));
}

void test_draw_reserve() {
	auto make = [](std::size_t deck_size) {
		auto d = Face::down;
		auto o = Open::position;
		std::vector<Mask> deck{
			deck::standard.begin(),
			deck::standard.begin() + deck_size,
		};
		State s{
			Limit::no,
			{
				{{d, d, d}, 0, false, o, 2, {}},
				{{}, 0, true, o, 2, {}},
			},
			deck,
			{evaluator::standard_high},
			{},
			{1, 2},
			0,
			{100, 100, 100},
			true,
		};

		s.apply_fold();
		s.apply_call();
		s.apply_call();

		return s;
	};
	const auto& d = deck::standard;
	auto s = make(12);

	s.apply_draw({d[0], d[3], d[6]});

	assert(s.private_card_mask(0) == (d[9] | d[10] | d[11]));

	s.apply_draw({d[1], d[4], d[7]});

	assert(s.private_card_mask(1) == (d[2] | d[5] | d[8]));

	s = make(9);
	s.apply_draw({d[0], d[3], d[6]});

	assert(s.private_card_mask(0) == (d[2] | d[5] | d[8]));

	s.apply_draw({d[1], d[4], d[7]});

	assert(s.private_card_mask(1) == (d[0] | d[1] | d[3]));
	assert(s.deck_card_mask() == (d[4] | d[6] | d[7]));
}

void test_all_in_runout() {
	State s{
		Limit::no,
		holdem(2, 2, 2, {}),
		deck::standard,
		{evaluator::standard_high},
		{},
		{1, 2},
		0,
		{2, 50},
		false,
	};

	s.apply_private_deal(cards("AcAd"));
	s.apply_private_deal(cards("7h2s"));

	check(s, 1, true, 1, {}, {}, {});
	s.apply_call();

	for (auto c : {"Ks9d3c", "4h", "Th"}) {
		assert(s.status() && !s.actor());

		s.apply_public_deal(cards(c));
	}

	assert(!s.status());
	assert((s.payoffs() == std::vector<Payoff>{2, -2}));
}

int main() {
	test_no_limit_texas_holdem();
	test_heads_up();
	test_short_all_in();
	test_pot_limit_omaha_holdem();
	test_fixed_limit_texas_holdem();
	test_seven_card_stud();
	test_razz();
	test_omaha_hi_lo();
	test_deuce_to_seven_lowball_triple_draw();
	test_kuhn_poker();
	test_community_card();
	test_automation();
	test_transgressions();
	test_all_in_runout();
	test_open_pair_big_bet();
	test_full_blind_straddle();
	test_pot_limit_overbet();
	test_short_bring_in();
	test_nonstandard_folds();
	test_draw_reserve();

	return 0;
}
