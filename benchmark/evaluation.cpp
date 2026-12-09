#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <omp/HandEvaluator.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <numeric>
#include <print>
#include <random>
#include <vector>

using namespace pokerkit;

double rate(std::size_t hand_count, auto evaluate) {
	double best{};

	for (std::size_t i{}; i < 5; ++i) {
		auto start = std::chrono::steady_clock::now();

		evaluate();

		std::chrono::duration<double> t =
			std::chrono::steady_clock::now() - start;

		best = std::max(best, hand_count / t.count());
	}

	return best;
}

omp::Hand to_omp_hand(const std::array<unsigned char, 7>& hand) {
	auto h = omp::Hand::empty();

	for (auto c : hand)
		h += omp::Hand(c);

	return h;
}

int main() {
	std::mt19937_64 rng{0};
	std::vector<unsigned char> deck(52);
	std::vector<Mask> card_masks;
	std::vector<std::array<unsigned char, 7>> hands(1000000);
	std::vector<Mask> masks;

	std::iota(deck.begin(), deck.end(), 0);

	for (auto c : deck)
		card_masks.push_back(
			to_card_mask({"23456789TJQKA"[c / 4], "shcd"[c % 4]})
		);

	for (auto& hand : hands) {
		Mask mask{};

		std::ranges::sample(deck, hand.begin(), 7, rng);

		for (auto c : hand)
			mask |= card_masks[c];

		masks.push_back(mask);
	}

	omp::HandEvaluator ompeval;

	for (std::size_t k{}; k < 2000000; ++k) {
		auto i = rng() % hands.size();
		auto j = rng() % hands.size();
		auto a = evaluator::standard_high(masks[i]);
		auto b = evaluator::standard_high(masks[j]);
		auto c = ompeval.evaluate(to_omp_hand(hands[i]));
		auto d = ompeval.evaluate(to_omp_hand(hands[j]));

		assert((a <=> b) == (c <=> d));
	}

	long long sum{};
	auto pokerkitpp_rate = rate(hands.size(), [&] {
		for (auto m : masks)
			sum += *evaluator::standard_high(m);
	});
	auto ompeval_rate = rate(hands.size(), [&] {
		for (const auto& hand : hands)
			sum += ompeval.evaluate(to_omp_hand(hand));
	});

	std::println("PokerKit++,{:.6g}", pokerkitpp_rate);
	std::println("OMPEval,{:.6g}", ompeval_rate);
	std::println(stderr, "{}", sum);
}
