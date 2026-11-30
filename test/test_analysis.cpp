#include <pokerkit/analysis.h>
#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace pokerkit;

Range combos(std::string_view rs, bool suited, bool offsuit) {
	Range r;

	for (auto s0 : raw_suits)
		for (auto s1 : raw_suits)
			if (s0 == s1 ? suited : offsuit) {
				std::string s{rs[0], s0, rs[1], s1};
				auto cm = to_card_mask(s);

				if (std::popcount(cm) == 2)
					r.push_back(cm);
			}

	std::ranges::sort(r);
	r.erase(std::ranges::unique(r).begin(), r.end());

	return r;
}

Range merge(std::initializer_list<Range> ranges) {
	Range r;

	for (const auto& s : ranges)
		r.insert(r.end(), s.begin(), s.end());

	std::ranges::sort(r);
	r.erase(std::ranges::unique(r).begin(), r.end());

	return r;
}

template<typename F> bool raises(F f) {
	try {
		f();
	} catch (const std::invalid_argument&) {
		return true;
	}

	return false;
}

void test_parse_range() {
	auto pair = [](std::string_view rs) {
		return combos(rs, false, true);
	};
	auto suited = [](std::string_view rs) {
		return combos(rs, true, false);
	};
	auto offsuit = [](std::string_view rs) {
		return combos(rs, false, true);
	};
	auto any = [](std::string_view rs) {
		return combos(rs, true, true);
	};

	assert(parse_range("JJ") == pair("JJ"));
	assert(parse_range("JJ").size() == 6);
	assert(parse_range("AK") == any("AK"));
	assert(parse_range("AK").size() == 16);
	assert(parse_range("QJs") == suited("QJ"));
	assert(parse_range("QTs") == suited("QT"));
	assert(parse_range("AKo") == offsuit("AK"));
	assert(parse_range("AKo").size() == 12);
	assert(
		parse_range("JJ+")
		== merge({pair("JJ"), pair("QQ"), pair("KK"), pair("AA")})
	);
	assert(parse_range("QT+") == merge({any("QT"), any("QJ")}));
	assert(parse_range("JTs+") == suited("JT"));
	assert(parse_range("JTo+") == offsuit("JT"));
	assert(parse_range("JJ-TT") == merge({pair("TT"), pair("JJ")}));
	assert(
		parse_range("JTs-KQs")
		== merge({suited("JT"), suited("QJ"), suited("KQ")})
	);
	assert(parse_range("AsKh") == Range{to_card_mask("AsKh")});
	assert(parse_range("2s3s") == Range{to_card_mask("2s3s")});
	assert(
		parse_range("4s5h;2s3s")
		== merge({{to_card_mask("4s5h")}, {to_card_mask("2s3s")}})
	);
	assert(
		parse_range("7s8s 27         AK ATs+")
		== merge({
			{to_card_mask("7s8s")},
			any("27"),
			any("AK"),
			suited("AT"),
			suited("AJ"),
			suited("AQ"),
			suited("AK"),
		})
	);
	assert(
		parse_range("99+,2h7s")
		== merge({
			pair("99"),
			pair("TT"),
			pair("JJ"),
			pair("QQ"),
			pair("KK"),
			pair("AA"),
			{to_card_mask("2h7s")},
		})
	);
	assert(parse_range("JJs").empty());
	assert(parse_range("JJo") == pair("JJ"));
	assert(parse_range("10s9s") == Range{to_card_mask("Ts9s")});
	assert(parse_range("AA+", ranks::regular).size() == 13 * 6);
	assert(parse_range("").empty());

	for (auto r : {"A2-A5", "1d", "AsK", "AKx", "22+x", "??"})
		assert(raises([&] { parse_range(r); }));

	assert(raises([&] { parse_range("22+", ranks::short_deck_holdem); }));
}

void test_calculate_equities() {
	std::mt19937_64 g{0};
	std::vector<Evaluator> high{evaluator::standard_high};
	auto sum = [](const std::vector<double>& es) {
		return std::accumulate(es.begin(), es.end(), 0.0);
	};
	auto es = calculate_equities(
		{parse_range("AsKs"), parse_range("2h2c")},
		{},
		2,
		5,
		deck::standard,
		high,
		10000,
		g
	);

	assert(es.size() == 2);
	assert(std::abs(sum(es) - 1) < 1e-9);

	es = calculate_equities(
		{parse_range("JsTs"), parse_range("AhAd")},
		to_card_mask("9s8s2c"),
		2,
		5,
		deck::standard,
		high,
		10000,
		g
	);

	assert(es.size() == 2);
	assert(std::abs(sum(es) - 1) < 1e-9);

	es = calculate_equities(
		{parse_range("AA"), parse_range("22")},
		{},
		2,
		5,
		deck::standard,
		high,
		100000,
		g
	);

	assert(std::abs(sum(es) - 1) < 1e-9);
	assert(std::abs(es[0] - 0.8222) < 0.01);

	es = calculate_equities(
		{parse_range("2h2c"), parse_range("3h3c"), parse_range("AsKs")},
		to_card_mask("QsJsTs"),
		2,
		5,
		deck::standard,
		high,
		10000,
		g
	);

	assert((es == std::vector<double>{0, 0, 1}));

	es = calculate_equities(
		{parse_range("2h2c"), parse_range("3h3c"), parse_range("AhKh")},
		to_card_mask("3s3d4c"),
		2,
		5,
		deck::standard,
		high,
		10000,
		g
	);

	assert((es == std::vector<double>{0, 1, 0}));

	es = calculate_equities(
		{parse_range("3d3h"), parse_range("3c3s")},
		to_card_mask("Tc8d6h4s"),
		2,
		5,
		deck::standard,
		high,
		10000,
		g
	);

	assert((es == std::vector<double>{0.5, 0.5}));

	std::function<std::uint64_t()> f = [&] {
		return g();
	};

	es = calculate_equities(
		{parse_range("AA"), parse_range("22")},
		{},
		2,
		5,
		deck::standard,
		high,
		100000,
		f
	);

	assert(std::abs(sum(es) - 1) < 1e-9);
	assert(std::abs(es[0] - 0.8222) < 0.01);

	Range sixes{to_card_mask("6s"), to_card_mask("6h6d")};

	es = calculate_equities(
		{sixes, parse_range("AsKs")},
		to_card_mask("2c3d4h5s7c"),
		2,
		5,
		deck::standard,
		high,
		10000,
		g
	);

	assert((es == std::vector<double>{1, 0}));
}

void test_scoops() {
	std::mt19937_64 g{0};
	auto bm = to_card_mask("KhQdJc9s8h");
	auto am = to_card_mask("AcAd2s3s");
	auto km = to_card_mask("KcKd4s5s");

	assert(!evaluator::omaha_eight_or_better_low(am, bm));
	assert(!evaluator::omaha_eight_or_better_low(km, bm));
	assert(evaluator::omaha(am, bm) < evaluator::omaha(km, bm));

	auto es = calculate_equities(
		{{am}, {km}},
		bm,
		4,
		5,
		deck::standard,
		{evaluator::omaha, evaluator::omaha_eight_or_better_low},
		1,
		g
	);

	assert((es == std::vector<double>{0, 1}));
}

void test_calculate_hand_strength() {
	std::mt19937_64 g{0};
	std::vector<Evaluator> high{evaluator::standard_high};

	assert(
		calculate_hand_strength(
			3,
			parse_range("3h3c"),
			to_card_mask("3s3d2c2h"),
			2,
			5,
			deck::standard,
			high,
			1000,
			g
		) == 1
	);
	assert(
		calculate_hand_strength(
			3,
			parse_range("AsKs"),
			to_card_mask("QsJsTs"),
			2,
			5,
			deck::standard,
			high,
			1000,
			g
		) == 1
	);

	auto s = calculate_hand_strength(
		2,
		parse_range("AKs"),
		{},
		2,
		5,
		deck::standard,
		high,
		100000,
		g
	);

	assert(std::abs(s - 0.67) < 0.01);
}

void test_errors() {
	std::mt19937_64 g{0};
	std::vector<Evaluator> high{evaluator::standard_high};
	auto equities = [&](
			const std::vector<Range>& hole_ranges,
			std::size_t board_dealing_count,
			const std::vector<Evaluator>& evaluators,
			std::size_t sample_count
	) {
		return calculate_equities(
			hole_ranges,
			{},
			2,
			board_dealing_count,
			deck::standard,
			evaluators,
			sample_count,
			g
		);
	};
	auto ak = parse_range("AsKs");
	auto aq = parse_range("AsQs");
	auto kk = parse_range("KK");
	auto qq = parse_range("QQ");

	assert(raises([&] { equities({ak, aq}, 5, high, 10); }));
	assert(raises([&] { equities({kk, qq}, 5, high, 0); }));
	assert(raises([&] { equities({parse_range("AsKsQs")}, 5, high, 10); }));
	assert(raises([&] { equities({kk, qq}, 2, high, 10); }));
	assert(raises([&] { equities({kk, qq}, 5, {}, 10); }));
	assert(raises([&] {
		equities(std::vector<Range>(24, Range{0}), 5, high, 10);
	}));
	assert(equities({}, 5, high, 10).empty());
}

void test_calculate_icm() {
	using Values = std::vector<double>;

	assert(
		calculate_icm({70, 30}, {50, 30, 20})
		== (Values{45.17857142857143, 32.25, 22.571428571428573})
	);
	assert(
		calculate_icm({50, 30, 20}, {25, 87, 88})
		== (Values{
			25.694532237673833,
			37.08928571428572,
			37.21618204804045,
		})
	);
	assert(
		calculate_icm({50, 30, 20}, {21, 89, 90})
		== (Values{
			24.850982800982806,
			37.51297613001525,
			37.63604106900196,
		})
	);
	assert(
		calculate_icm({50, 30, 20}, {198, 1, 1})
		== (Values{
			49.799497487437044,
			25.100251256281343,
			25.100251256281343,
		})
	);
	assert(calculate_icm({50, 30, 20}, {100, 100}) == (Values{40, 40}));
	assert(
		calculate_icm({50, 30, 20}, {100, 0, 100})
		== (Values{40, 20, 40})
	);
	assert(calculate_icm({10}, {0, 0}) == (Values{5, 5}));
	assert(calculate_icm({}, {1, 2}) == (Values{0, 0}));
	assert(calculate_icm({10}, {}).empty());

	auto icms = calculate_icm({50, 30, 20}, {100, 0, 50});

	assert(std::abs(icms[0] - 130.0 / 3) < 1e-9);
	assert(std::abs(icms[1] - 20) < 1e-9);
	assert(std::abs(icms[2] - 110.0 / 3) < 1e-9);

	for (const auto& chips : {Values{3, 0, 0, 7}, Values{0, 0, 0}}) {
		auto vs = calculate_icm({50, 30, 20}, chips);
		auto s = std::accumulate(vs.begin(), vs.end(), 0.0);

		assert(std::abs(s - 100) < 1e-9);
	}

	assert(raises([] { calculate_icm({10}, {1, -1}); }));
}

int main() {
	test_parse_range();
	test_calculate_equities();
	test_scoops();
	test_calculate_hand_strength();
	test_errors();
	test_calculate_icm();

	return 0;
}
