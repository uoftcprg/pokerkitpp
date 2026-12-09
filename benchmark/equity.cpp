#include <pokerkit/analysis.h>
#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <omp/EquityCalculator.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <print>
#include <random>
#include <string>
#include <vector>

using namespace pokerkit;

std::mt19937_64 rng{0};
std::vector<Evaluator> evaluators{evaluator::standard_high};

void ompeval(
		const std::string& task,
		const std::string& name,
		const std::vector<omp::CardRange>& ranges,
		const std::string& board
) {
	double best{};
	double estimate{};

	for (std::size_t i{}; i < 3; ++i) {
		omp::EquityCalculator calculator;

		calculator.setTimeLimit(2);
		calculator.start(
			ranges,
			omp::CardRange::getCardMask(board),
			0,
			false,
			0,
			nullptr,
			0.05,
			1
		);
		calculator.wait();

		auto results = calculator.getResults();

		best = std::max(best, results.hands / results.time);
		estimate = results.equity[0];
	}

	std::println(
		"{},\"{}\",OMPEval,{:.6g},{:.6f}",
		task,
		name,
		best,
		estimate
	);
}

void equity(
		const std::string& name,
		const std::vector<std::string>& hands,
		const std::string& board
) {
	std::vector<Range> ranges;
	std::vector<omp::CardRange> omp_ranges;
	auto board_mask = to_card_mask(board);
	double best{};
	double estimate{};

	for (const auto& hand : hands) {
		ranges.push_back(parse_range(hand));
		omp_ranges.emplace_back(hand);
	}

	for (std::size_t i{}; i < 3; ++i) {
		auto start = std::chrono::steady_clock::now();
		auto equities = calculate_equities(
			ranges,
			board_mask,
			2,
			5,
			deck::standard,
			evaluators,
			1000000,
			rng
		);
		std::chrono::duration<double> t =
			std::chrono::steady_clock::now() - start;

		best = std::max(best, 1000000 / t.count());
		estimate = equities[0];
	}

	std::println(
		"equity,\"{}\",PokerKit++,{:.6g},{:.6f}",
		name,
		best,
		estimate
	);
	ompeval("equity", name, omp_ranges, board);
}

void strength(
		const std::string& name,
		const std::string& hand,
		std::size_t opponent_count,
		const std::string& board
) {
	auto range = parse_range(hand);
	auto board_mask = to_card_mask(board);
	std::vector<omp::CardRange> omp_ranges{hand};
	double best{};
	double estimate{};

	for (std::size_t i{}; i < opponent_count; ++i)
		omp_ranges.emplace_back("random");

	for (std::size_t i{}; i < 3; ++i) {
		auto start = std::chrono::steady_clock::now();
		auto hand_strength = calculate_hand_strength(
			opponent_count + 1,
			range,
			board_mask,
			2,
			5,
			deck::standard,
			evaluators,
			1000000,
			rng
		);
		std::chrono::duration<double> t =
			std::chrono::steady_clock::now() - start;

		best = std::max(best, 1000000 / t.count());
		estimate = hand_strength;
	}

	std::println(
		"strength,\"{}\",PokerKit++,{:.6g},{:.6f}",
		name,
		best,
		estimate
	);
	ompeval("strength", name, omp_ranges, board);
}

int main() {
	equity("AKs vs QQ, preflop", {"AKs", "QQ"}, "");
	equity(
		"AhKh vs QsQd vs JcTc, preflop",
		{"AhKh", "QsQd", "JcTc"},
		""
	);
	equity(
		"TT+,AQs+,AKo vs 77+,A9s+,KTs+,QJs,AJo+,KQo, preflop",
		{"TT+,AQs+,AKo", "77+,A9s+,KTs+,QJs,AJo+,KQo"},
		""
	);
	equity("AhKh vs QsQd, flop Qh7h2c", {"AhKh", "QsQd"}, "Qh7h2c");
	strength("AKs vs 1 random hand, preflop", "AKs", 1, "");
	strength("AhKh vs 2 random hands, flop Qh7h2c", "AhKh", 2, "Qh7h2c");
	strength("72o vs 5 random hands, preflop", "72o", 5, "");
}
