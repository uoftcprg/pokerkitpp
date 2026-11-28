#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <functional>
#include <ranges>
#include <vector>
#include <cassert>

using namespace pokerkit;
using namespace std::placeholders;

auto to_string2 = static_cast<std::string (*)(Mask)>(to_string);

void test_lookup_standard() {
	auto& l = lookup::standard;
	auto ms = submasks(mask_bits(deck::standard), 5)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xE54CF3C53E9DC481ULL);
}

void test_lookup_standard2() {
	auto& l = lookup::standard2;
	auto ms = submasks(mask_bits(deck::standard), 5)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xDFBD27CA766CCEB1ULL);
}

void test_lookup_short_deck_holdem() {
	auto& l = lookup::short_deck_holdem;
	auto ms = submasks(mask_bits(deck::short_deck_holdem), 5)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xAA3FB6F759C80CCDULL);
}

void test_lookup_eight_or_better() {
	auto& l = lookup::eight_or_better;
	auto ms = submasks(mask_bits(deck::regular), 5)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xA93BE4105984108DULL);
}

void test_lookup_regular() {
	auto& l = lookup::regular;
	auto ms = submasks(mask_bits(deck::regular), 5)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0x7DEBC6100635AD3DULL);
}

void test_lookup_badugi() {
	auto& l = lookup::badugi;
	auto ms = std::views::iota(1, 5)
		| std::views::transform(
			std::bind(submasks, mask_bits(deck::regular), _1)
		)
		| std::views::join
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xEC0CACFA30E4F85BULL);
}

void test_lookup_standard_badugi() {
	auto& l = lookup::standard_badugi;
	auto ms = std::views::iota(1, 5)
		| std::views::transform(
			std::bind(submasks, mask_bits(deck::standard), _1)
		)
		| std::views::join
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0x7769E20EE5A50F43ULL);
}

void test_lookup_kuhn_poker() {
	auto& l = lookup::kuhn_poker;
	auto ms = submasks(mask_bits(deck::kuhn_poker), 1)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xE5365294751868C4ULL);
}

void test_lookup_leduc_holdem() {
	auto& l = lookup::leduc_holdem;
	auto ms = submasks(mask_bits(deck::leduc_holdem), 2)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0x80310F27A06E338CULL);
}

void test_lookup_rhode_island_holdem() {
	auto& l = lookup::rhode_island_holdem;
	auto ms = submasks(mask_bits(deck::standard), 3)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0x6AE519AFE74F48A3ULL);
}

void test_lookup_numeral211_holdem() {
	auto& l = lookup::numeral211_holdem;
	auto ms = submasks(mask_bits(deck::numeral211_holdem), 3)
		| std::ranges::to<std::vector>()
		| std::views::filter(std::bind(&Lookup::test, &l, _1))
		| std::ranges::to<std::vector>();

	std::ranges::stable_sort(ms, {}, std::bind(&Lookup::query, &l, _1));

	auto s = ms
		| std::views::transform(to_string2)
		| std::views::join_with('\n')
		| std::ranges::to<std::string>();
	auto h = FNV_1a(s);

	assert(h == 0xD05D51273F0092D5ULL);
}

int main() {
	test_lookup_standard();
	test_lookup_standard2();
	test_lookup_short_deck_holdem();
	test_lookup_eight_or_better();
	test_lookup_regular();
	test_lookup_badugi();
	test_lookup_standard_badugi();
	test_lookup_kuhn_poker();
	test_lookup_leduc_holdem();
	test_lookup_rhode_island_holdem();
	test_lookup_numeral211_holdem();

	return 0;
}
