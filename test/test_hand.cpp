#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <cassert>
#include <random>

using namespace pokerkit;

void test_evaluator_standard_high() {
	auto e = evaluator::standard_high;
	auto a = e(to_card_mask("Ac9c"), to_card_mask("AhKhQhJhTh"));
	auto b = e(to_card_mask("AhKhQhJhTh"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("7c5d4h3s2c")),
		e(to_card_mask("7c6d4h3s2c")),
		e(to_card_mask("8c7d6h4s2c")),
		e(to_card_mask("AcAsAd2s4s")),
		e(to_card_mask("TsJsQsKsAs")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_standard_low() {
	auto e = evaluator::standard_low;
	auto a = e(to_card_mask("Ac9c"), to_card_mask("AhKhQhJhTh"));
	auto b = e(to_card_mask("AcQhJhTh9c"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("TsJsQsKsAs")),
		e(to_card_mask("AcAsAd2s4s")),
		e(to_card_mask("2c2d7h8s9c")),
		e(to_card_mask("Ac2d3h4s5c")),
		e(to_card_mask("Kc5d4h3s2c")),
		e(to_card_mask("8c7d6h4s2c")),
		e(to_card_mask("7c6d4h3s2c")),
		e(to_card_mask("7c5d4h3s2c")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_short_deck_holdem() {
	auto e = evaluator::short_deck_holdem;
	auto a = e(to_card_mask("AcKs"), to_card_mask("AhAsKcJsTs"));
	auto b = e(to_card_mask("AcAhAsKcKs"));

	assert(a == b);

	a = e(to_card_mask("AcAd"), to_card_mask("6s7cKcKd"));
	b = e(to_card_mask("AcAdKcKd7c"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("6c7d8h9sJc")),
		e(to_card_mask("7c7d7hTsQc")),
		e(to_card_mask("As6c7h8h9h")),
		e(to_card_mask("AsAhKcKhKd")),
		e(to_card_mask("6s7s8sTsQs")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_eight_or_better_low() {
	auto e = evaluator::eight_or_better_low;
	auto a = e(to_card_mask("As2s"), to_card_mask("2c3c4c5c6c"));
	auto b = e(to_card_mask("Ad2d3d4d5d"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("8c7d6h4s2c")),
		e(to_card_mask("7c5d4h3s2c")),
		e(to_card_mask("5d4h3s2dAd")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_regular_low() {
	auto e = evaluator::regular_low;
	auto a = e(to_card_mask("AcAd"), to_card_mask("AhAsKcQdQh"));
	auto b = e(to_card_mask("AcAsQdQhKc"));

	assert(a == b);

	a = e(to_card_mask("AcAd"), to_card_mask("AhAsKcQd"));
	b = e(to_card_mask("AdAhAsKcQd"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("KhKsKcKdAc")),
		e(to_card_mask("2s2c3s3cAh")),
		e(to_card_mask("6c4d3h2sAc")),
		e(to_card_mask("Ac2c3c4c5c")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_greek() {
	auto e = evaluator::greek;
	auto a = e(to_card_mask("Ac2d"), to_card_mask("QdJdTh2sKs"));
	auto b = e(to_card_mask("2s2dAcKsQd"));

	assert(a == b);

	a = e(to_card_mask("AsKs"), to_card_mask("QdJdTh2s2d"));
	b = e(to_card_mask("AsKsQdJdTh"));

	assert(a == b);

	a = e(to_card_mask("Ac9c"), to_card_mask("AhKhQhJhTh"));
	b = e(to_card_mask("AcAhKhQh9c"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("7c5d4h3s2c")),
		e(to_card_mask("7c6d4h3s2c")),
		e(to_card_mask("8c7d6h4s2c")),
		e(to_card_mask("AcAsAd2s4s")),
		e(to_card_mask("TsJsQsKsAs")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_omaha() {
	auto e = evaluator::omaha;
	auto a = e(to_card_mask("6c7c8c9c"), to_card_mask("8s9sTc"));
	auto b = e(to_card_mask("6c7c8s9sTc"));

	assert(a == b);

	a = e(to_card_mask("6c7c8s9s"), to_card_mask("8c9cTc"));
	b = e(to_card_mask("6c7c8c9cTc"));

	assert(a == b);

	a = e(to_card_mask("6c7c8c9c"), to_card_mask("8s9sTc9hKs"));
	b = e(to_card_mask("8c8s9c9s9h"));

	assert(a == b);

	a = e(to_card_mask("6c7c8sAh"), to_card_mask("As9cTc2sKs"));
	b = e(to_card_mask("AhAsKsTc8s"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("7c5d4h3s2c")),
		e(to_card_mask("7c6d4h3s2c")),
		e(to_card_mask("8c7d6h4s2c")),
		e(to_card_mask("AcAsAd2s4s")),
		e(to_card_mask("TsJsQsKsAs")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_omaha_eight_or_better_low() {
	auto e = evaluator::omaha_eight_or_better_low;
	auto a = e(to_card_mask("As2s3s4s"), to_card_mask("2c3c4c5c6c"));
	auto b = e(to_card_mask("Ad2d3d4d5d"));

	assert(a == b);

	a = e(to_card_mask("As6s7s8s"), to_card_mask("2c3c4c5c6c"));
	b = e(to_card_mask("Ad2d3d4d6d"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("8c7d6h4s2c")),
		e(to_card_mask("7c5d4h3s2c")),
		e(to_card_mask("5d4h3s2dAd")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_badugi() {
	auto e = evaluator::badugi;
	auto a = e(to_card_mask("2s4c5d6h"), to_card_mask(""));
	auto b = e(to_card_mask("2s4c5d6h"));

	assert(a == b);

	a = e(to_card_mask("2s3s4d7h"), to_card_mask(""));
	b = e(to_card_mask("2s4d7h"));

	assert(a == b);

	a = e(to_card_mask("KcKdKhKs"), to_card_mask(""));
	b = e(to_card_mask("Ks"));

	assert(a == b);

	a = e(to_card_mask("Ac2c3c4c"), to_card_mask(""));
	b = e(to_card_mask("Ac"));

	assert(a == b);

	a = e(to_card_mask("AcAdAhAs"), to_card_mask(""));
	b = e(to_card_mask("As"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("Kc")),
		e(to_card_mask("Ac")),
		e(to_card_mask("4c8dKh")),
		e(to_card_mask("Ac2d3h5s")),
		e(to_card_mask("Ac2d3h4s")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_standard_badugi() {
	auto e = evaluator::standard_badugi;
	auto a = e(to_card_mask("Ac2c3c4c"), to_card_mask(""));
	auto b = e(to_card_mask("2c"));

	assert(a == b);

	a = e(to_card_mask("2s3d3c4d"), to_card_mask(""));
	b = e(to_card_mask("2s3c3d4d"));

	assert(a == b);
}

void test_evaluator_kuhn_poker() {
	auto e = evaluator::kuhn_poker;
	auto a = e(to_card_mask("Ks"), to_card_mask(""));
	auto b = e(to_card_mask("Ks"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("Js")),
		e(to_card_mask("Qs")),
		e(to_card_mask("Ks")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_leduc_holdem() {
	auto e = evaluator::leduc_holdem;
	auto a = e(to_card_mask("Ks"), to_card_mask("Qh"));
	auto b = e(to_card_mask("KsQh"));

	assert(a == b);

	a = e(to_card_mask("JhKh"));
	b = e(to_card_mask("JsKh"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("JsQh")),
		e(to_card_mask("JhKh")),
		e(to_card_mask("QsKs")),
		e(to_card_mask("JhJs")),
		e(to_card_mask("QhQs")),
		e(to_card_mask("KhKs")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_rhode_island_holdem() {
	auto e = evaluator::rhode_island_holdem;
	auto a = e(to_card_mask("Ks"), to_card_mask("QdAh"));
	auto b = e(to_card_mask("KsQdAh"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("JsJc2h")),
		e(to_card_mask("2sQsAs")),
		e(to_card_mask("KcQdAh")),
		e(to_card_mask("3s3c3h")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_numeral211_holdem() {
	auto e = evaluator::numeral211_holdem;
	auto a = e(to_card_mask("As"), to_card_mask("Td9h"));
	auto b = e(to_card_mask("AsTd9h"));

	assert(a == b);

	auto hs = {
		e(to_card_mask("8s9cAh")),
		e(to_card_mask("2s2c3h")),
		e(to_card_mask("2s5s9s")),
		e(to_card_mask("As2c3h")),
		e(to_card_mask("9sTcAh")),
		e(to_card_mask("4s4c4h")),
		e(to_card_mask("8s9sTs")),
	};

	assert(std::ranges::is_sorted(hs));
}

void test_evaluator_tables() {
	std::mt19937_64 g{0};
	auto evaluate = [](const Evaluator& e, Mask card_mask) {
		Hand h;

		for (auto m : submasks(card_mask & e.lookup.card_mask(), 5))
			if (auto v = e.lookup.find(m)) {
				auto w = e.low ? -*v : *v;

				h = std::max(h.value_or(w), w);
			}

		return h;
	};
	auto es = {
		evaluator::standard_high,
		evaluator::standard_low,
		evaluator::short_deck_holdem,
		evaluator::eight_or_better_low,
		evaluator::regular_low,
	};

	for (const auto& e : es)
		for (auto i = 0; i < 30000; ++i) {
			Mask m{};
			auto s = mask(to_suit(g() % suit_count));

			while (i % 2 && std::popcount(m) < 5)
				m |= mask(to_rank(g() % rank_count)) * s;

			while (std::popcount(m) < 5 + i % 3)
				m |= 1ULL << g() % (rank_count * suit_count);

			assert(e(m) == evaluate(e, m));
		}
}

void test_table_tallies() {
	std::mt19937_64 g{0};
	auto es = {
		evaluator::standard_high,
		evaluator::standard_low,
		evaluator::short_deck_holdem,
		evaluator::eight_or_better_low,
		evaluator::regular_low,
	};

	for (const auto& e : es) {
		const auto& t = *e.table;
		auto z = t.tally({});

		for (auto i = 0; i < 30000; ++i) {
			Mask m{};

			while (std::popcount(m) < 1 + i % 9)
				m |= 1ULL << g() % (rank_count * suit_count);

			auto u = t.tally(m);
			auto s = z;

			for (auto b : bits(m))
				s += t.tally(b) - z;

			assert(s == u);

			if (e.low)
				assert(t.evaluate<true>(m, u) == e(m));
			else
				assert(t.evaluate<false>(m, u) == e(m));
		}
	}
}

int main() {
	test_evaluator_standard_high();
	test_evaluator_standard_low();
	test_evaluator_short_deck_holdem();
	test_evaluator_eight_or_better_low();
	test_evaluator_regular_low();
	test_evaluator_greek();
	test_evaluator_omaha();
	test_evaluator_omaha_eight_or_better_low();
	test_evaluator_badugi();
	test_evaluator_standard_badugi();
	test_evaluator_kuhn_poker();
	test_evaluator_leduc_holdem();
	test_evaluator_rhode_island_holdem();
	test_evaluator_numeral211_holdem();
	test_evaluator_tables();
	test_table_tallies();

	return 0;
}
