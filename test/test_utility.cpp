#include <pokerkit/utility.h>

#include <bit>
#include <cassert>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace pokerkit;

void test_combinations() {
	std::vector<int> v;
	std::vector<std::vector<int>> o;
	std::vector<std::vector<int>> r;

	v = {0, 1, 2, 3};
	o = combinations(v, 2) | std::ranges::to<std::vector>();
	r = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};

	assert(o == r);

	v = {0, 1, 2, 3, 4};
	o = combinations(v, 3) | std::ranges::to<std::vector>();
	r = {
		{0, 1, 2},
		{0, 1, 3},
		{0, 1, 4},
		{0, 2, 3},
		{0, 2, 4},
		{0, 3, 4},
		{1, 2, 3},
		{1, 2, 4},
		{1, 3, 4},
		{2, 3, 4},
	};

	assert(o == r);

	v = {0, 1, 2, 3, 4, 5};
	o = combinations(v, 1) | std::ranges::to<std::vector>();
	r = {{0}, {1}, {2}, {3}, {4}, {5}};

	assert(o == r);

	v = {0, 1, 2, 3, 4, 5, 6};
	o = combinations(v, 7) | std::ranges::to<std::vector>();
	r = {{0, 1, 2, 3, 4, 5, 6}};

	assert(o == r);

	v = {0, 1, 2, 3, 4, 5, 6, 7};
	o = combinations(v, 0) | std::ranges::to<std::vector>();
	r = {{}};

	assert(o == r);

	v = {0, 1, 2, 3, 4, 5, 6, 7};
	o = combinations(v, 9) | std::ranges::to<std::vector>();
	r = {};

	assert(o == r);
}

void test_FNV_1a() {
	auto d = "Hello, World!";
	auto o = FNV_1a(d);
	auto r = 0x6EF05BD7CC857C54ULL;

	assert(o == r);
}

void test_bits() {
	auto m = 0b11001101ULL;
	auto o = bits(m) | std::ranges::to<std::vector>();
	std::vector<Mask> r{
		0b00000001ULL,
		0b00000100ULL,
		0b00001000ULL,
		0b01000000ULL,
		0b10000000ULL,
	};

	assert(o == r);
}

void test_submasks() {
	auto m = 0b11001101ULL;
	auto k = 3;
	auto o = submasks(m, k) | std::ranges::to<std::vector>();
	std::vector<Mask> r{
		0b00001101ULL,
		0b01000101ULL,
		0b01001001ULL,
		0b01001100ULL,
		0b10000101ULL,
		0b10001001ULL,
		0b10001100ULL,
		0b11000001ULL,
		0b11000100ULL,
		0b11001000ULL,
	};

	assert(o == r);
}

void test_mask_bits() {
	std::vector<Mask> ms{
		0b00000001ULL,
		0b00000100ULL,
		0b00001000ULL,
		0b01000000ULL,
		0b10000000ULL,
	};
	auto o = mask_bits(ms);
	auto r = 0b11001101ULL;

	assert(o == r);
}

void test_Suit() {
	assert(suit_count == 4);
	assert(suits.size() == suit_count);
	assert(raw_suits.size() == suit_count);
	assert(std::popcount(suit_mask) == suit_count);

	assert(ordinal(Suit::club) == 0);
	assert(ordinal(Suit::diamond) == 1);
	assert(ordinal(Suit::heart) == 2);
	assert(ordinal(Suit::spade) == 3);

	assert(mask(Suit::club) == 0b0001);
	assert(mask(Suit::diamond) == 0b0010);
	assert(mask(Suit::heart) == 0b0100);
	assert(mask(Suit::spade) == 0b1000);

	assert(to_suit(Ordinal{0}) == Suit::club);
	assert(to_suit(Ordinal{1}) == Suit::diamond);
	assert(to_suit(Ordinal{2}) == Suit::heart);
	assert(to_suit(Ordinal{3}) == Suit::spade);

	assert(to_suit('c') == Suit::club);
	assert(to_suit('d') == Suit::diamond);
	assert(to_suit('h') == Suit::heart);
	assert(to_suit('s') == Suit::spade);

	assert(to_char(Suit::club) == 'c');
	assert(to_char(Suit::diamond) == 'd');
	assert(to_char(Suit::heart) == 'h');
	assert(to_char(Suit::spade) == 's');
}

void test_Rank() {
	assert(rank_count == 13);
	assert(raw_ranks.size() == rank_count);
	assert(std::popcount(rank_mask) == rank_count);

	auto s = suits
		| std::views::transform(static_cast<char (*)(Suit)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "cdhs");

	assert(ordinal(Rank::ace) == 0);
	assert(ordinal(Rank::deuce) == 1);
	assert(ordinal(Rank::trey) == 2);
	assert(ordinal(Rank::four) == 3);
	assert(ordinal(Rank::five) == 4);
	assert(ordinal(Rank::six) == 5);
	assert(ordinal(Rank::seven) == 6);
	assert(ordinal(Rank::eight) == 7);
	assert(ordinal(Rank::nine) == 8);
	assert(ordinal(Rank::ten) == 9);
	assert(ordinal(Rank::jack) == 10);
	assert(ordinal(Rank::queen) == 11);
	assert(ordinal(Rank::king) == 12);

	assert(mask(Rank::ace) == 1ULL << 0 * suit_count);
	assert(mask(Rank::deuce) == 1ULL << 1 * suit_count);
	assert(mask(Rank::trey) == 1ULL << 2 * suit_count);
	assert(mask(Rank::four) == 1ULL << 3 * suit_count);
	assert(mask(Rank::five) == 1ULL << 4 * suit_count);
	assert(mask(Rank::six) == 1ULL << 5 * suit_count);
	assert(mask(Rank::seven) == 1ULL << 6 * suit_count);
	assert(mask(Rank::eight) == 1ULL << 7 * suit_count);
	assert(mask(Rank::nine) == 1ULL << 8 * suit_count);
	assert(mask(Rank::ten) == 1ULL << 9 * suit_count);
	assert(mask(Rank::jack) == 1ULL << 10 * suit_count);
	assert(mask(Rank::queen) == 1ULL << 11 * suit_count);
	assert(mask(Rank::king) == 1ULL << 12 * suit_count);

	assert(to_rank(Ordinal{0}) == Rank::ace);
	assert(to_rank(Ordinal{1}) == Rank::deuce);
	assert(to_rank(Ordinal{2}) == Rank::trey);
	assert(to_rank(Ordinal{3}) == Rank::four);
	assert(to_rank(Ordinal{4}) == Rank::five);
	assert(to_rank(Ordinal{5}) == Rank::six);
	assert(to_rank(Ordinal{6}) == Rank::seven);
	assert(to_rank(Ordinal{7}) == Rank::eight);
	assert(to_rank(Ordinal{8}) == Rank::nine);
	assert(to_rank(Ordinal{9}) == Rank::ten);
	assert(to_rank(Ordinal{10}) == Rank::jack);
	assert(to_rank(Ordinal{11}) == Rank::queen);
	assert(to_rank(Ordinal{12}) == Rank::king);

	assert(to_rank('A') == Rank::ace);
	assert(to_rank('2') == Rank::deuce);
	assert(to_rank('3') == Rank::trey);
	assert(to_rank('4') == Rank::four);
	assert(to_rank('5') == Rank::five);
	assert(to_rank('6') == Rank::six);
	assert(to_rank('7') == Rank::seven);
	assert(to_rank('8') == Rank::eight);
	assert(to_rank('9') == Rank::nine);
	assert(to_rank('T') == Rank::ten);
	assert(to_rank('J') == Rank::jack);
	assert(to_rank('Q') == Rank::queen);
	assert(to_rank('K') == Rank::king);

	assert(to_char(Rank::ace) == 'A');
	assert(to_char(Rank::deuce) == '2');
	assert(to_char(Rank::trey) == '3');
	assert(to_char(Rank::four) == '4');
	assert(to_char(Rank::five) == '5');
	assert(to_char(Rank::six) == '6');
	assert(to_char(Rank::seven) == '7');
	assert(to_char(Rank::eight) == '8');
	assert(to_char(Rank::nine) == '9');
	assert(to_char(Rank::ten) == 'T');
	assert(to_char(Rank::jack) == 'J');
	assert(to_char(Rank::queen) == 'Q');
	assert(to_char(Rank::king) == 'K');
}

void test_ranks() {
	std::string s;

	s = ranks::standard
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "23456789TJQKA");

	s = ranks::short_deck_holdem
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "6789TJQKA");

	s = ranks::regular
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "A23456789TJQK");

	s = ranks::eight_or_better_low
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "A2345678");

	s = ranks::kuhn_poker
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "JQK");

	s = ranks::numeral211_holdem
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "23456789TA");

	s = ranks::royal_poker
		| std::views::transform(static_cast<char (*)(Rank)>(to_char))
		| std::ranges::to<std::string>();

	assert(s == "TJQKA");
}

void test_Card() {
	auto c = std::make_pair(Rank::deuce, Suit::club);
	const auto c2 = c;

	assert(rank(c) == Rank::deuce);
	assert(suit(c) == Suit::club);
	assert(rank(c2) == Rank::deuce);
	assert(suit(c2) == Suit::club);
	assert(ordinal(c) == 4);
	assert(mask(c) == 0b10000ULL);
	assert(to_card(Rank::deuce, Suit::club) == c);
	assert(to_card(4) == c);
	assert(to_card(std::make_tuple(Rank::deuce, Suit::club)) == c);
	assert(to_card('2', 'c') == c);
	assert(to_card("2c") == c);
	assert(to_string(c) == "2c");

	Mask cm{0b11000ULL};
	Mask rm{0b10001ULL};
	Mask sm{0b1001ULL};

	assert(to_rank_mask(cm) == rm);
	assert(to_suit_mask(cm) == sm);
	assert(to_card_mask("As2c") == cm);
	assert(paired(to_card_mask("2sKh2h")));
	assert(paired(to_card_mask("2s2c2h")));
	assert(unpaired(to_card_mask("")));
	assert(unpaired(to_card_mask("2sKh")));
	assert(suited(to_card_mask("")));
	assert(suited(to_card_mask("2s")));
	assert(suited(to_card_mask("2hKh3h")));
	assert(unsuited(to_card_mask("2sKh3s")));
	assert(rainbow(to_card_mask("")));
	assert(rainbow(to_card_mask("2s")));
	assert(rainbow(to_card_mask("2sKh3c")));
	assert(!rainbow(to_card_mask("2hKh3c")));
	assert(to_string(cm) == "As2c");
}

void test_deck() {
	std::string s;

	s = to_string(mask_bits(deck::standard));

	assert(FNV_1a(s) == 0xFCFDD2F116C11249ULL);

	s = to_string(mask_bits(deck::short_deck_holdem));

	assert(FNV_1a(s) == 0x6FF1A9FC468D4581ULL);

	s = to_string(mask_bits(deck::regular));

	assert(FNV_1a(s) == 0xFCFDD2F116C11249ULL);

	s = to_string(mask_bits(deck::kuhn_poker));

	assert(FNV_1a(s) == 0xBCFE809C798794BCULL);

	s = to_string(mask_bits(deck::leduc_holdem));

	assert(FNV_1a(s) == 0xED3E181116A4AA94ULL);

	s = to_string(mask_bits(deck::numeral211_holdem));

	assert(FNV_1a(s) == 0x343E083DFBBF7495ULL);

	s = to_string(mask_bits(deck::royal_poker));

	assert(FNV_1a(s) == 0x43FF98527E190E89ULL);
}

int main() {
	test_combinations();
	test_FNV_1a();
	test_bits();
	test_submasks();
	test_mask_bits();
	test_Suit();
	test_Rank();
	test_ranks();
	test_Card();
	test_deck();

	return 0;
}
