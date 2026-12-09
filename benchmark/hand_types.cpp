#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <print>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace pokerkit;

std::mt19937_64 rng{0};
long long sum{};

template<const Evaluator& e>
void run(
		const std::string& name,
		std::vector<Mask> deck,
		std::size_t hole_count,
		std::size_t board_count
) {
	std::vector<std::pair<Mask, Mask>> deals;

	for (std::size_t i{}; i < 100000; ++i) {
		Mask hole{};
		Mask board{};

		std::ranges::shuffle(deck, rng);

		for (std::size_t j{}; j < hole_count; ++j)
			hole |= deck[j];

		for (std::size_t j{}; j < board_count; ++j)
			board |= deck[hole_count + j];

		deals.emplace_back(hole, board);
	}

	double best{};

	for (std::size_t i{}; i < 5; ++i) {
		auto start = std::chrono::steady_clock::now();

		for (std::size_t j{}; j < 10; ++j)
			for (auto [hole, board] : deals)
				sum += e(hole, board).value_or(0);

		std::chrono::duration<double> t =
			std::chrono::steady_clock::now() - start;

		best = std::max(best, 10 * deals.size() / t.count());
	}

	std::println("{},PokerKit++,{:.6g}", name, best);
}

int main() {
	run<evaluator::standard_high>(
		"Standard high (2 + 5 cards)",
		deck::standard,
		2,
		5
	);
	run<evaluator::standard_low>(
		"Standard low (5 cards)",
		deck::standard,
		5,
		0
	);
	run<evaluator::short_deck_holdem>(
		"Short-deck hold'em (2 + 5 cards)",
		deck::short_deck_holdem,
		2,
		5
	);
	run<evaluator::eight_or_better_low>(
		"Eight-or-better low (7 cards)",
		deck::standard,
		7,
		0
	);
	run<evaluator::regular_low>(
		"Regular low (7 cards)",
		deck::standard,
		7,
		0
	);
	run<evaluator::greek>(
		"Greek hold'em (2 + 5 cards)",
		deck::standard,
		2,
		5
	);
	run<evaluator::omaha>(
		"Omaha hold'em (4 + 5 cards)",
		deck::standard,
		4,
		5
	);
	run<evaluator::omaha_eight_or_better_low>(
		"Omaha eight-or-better low (4 + 5 cards)",
		deck::standard,
		4,
		5
	);
	run<evaluator::badugi>("Badugi (4 cards)", deck::standard, 4, 0);
	run<evaluator::standard_badugi>(
		"Standard badugi (4 cards)",
		deck::standard,
		4,
		0
	);
	run<evaluator::kuhn_poker>(
		"Kuhn poker (1 card)",
		deck::kuhn_poker,
		1,
		0
	);
	run<evaluator::leduc_holdem>(
		"Leduc hold'em (1 + 1 cards)",
		deck::leduc_holdem,
		1,
		1
	);
	run<evaluator::rhode_island_holdem>(
		"Rhode Island hold'em (1 + 2 cards)",
		deck::standard,
		1,
		2
	);
	run<evaluator::numeral211_holdem>(
		"Numeral211 hold'em (1 + 2 cards)",
		deck::numeral211_holdem,
		1,
		2
	);
	std::println(stderr, "{}", sum);
}
