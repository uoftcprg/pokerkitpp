#include <pokerkit/hand.h>
#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <print>
#include <string>
#include <vector>

using namespace pokerkit;

std::size_t hand_count;
std::size_t deck_hand_count;
std::size_t mismatch_count;

Hand enumerate(const Evaluator& e, Mask card_mask) {
	std::vector<Mask> cards;
	Hand best;

	for (auto c : bits(card_mask & e.lookup.card_mask()))
		cards.push_back(c);

	for (unsigned i{}; i < 1U << cards.size(); ++i) {
		if (std::popcount(i) != 5)
			continue;

		Mask mask{};

		for (std::size_t j{}; j < cards.size(); ++j)
			if (i >> j & 1)
				mask |= cards[j];

		if (auto value = e.lookup.find(mask)) {
			auto strength = e.low ? -*value : *value;

			best = std::max(best.value_or(strength), strength);
		}
	}

	return best;
}

void check(const Evaluator& e, Mask card_mask) {
	const auto& t = *e.table;
	auto tally = t.tally(card_mask);
	auto expected = enumerate(e, card_mask);
	auto actual = e.low
		? t.evaluate<true>(card_mask, tally)
		: t.evaluate<false>(card_mask, tally);

	++hand_count;
	deck_hand_count += !(card_mask & ~e.lookup.card_mask());
	mismatch_count += e(card_mask) != expected || actual != expected;
}

void visit(
		const Evaluator& e,
		Mask card_mask,
		std::size_t first,
		std::size_t card_count
) {
	if (!card_count) {
		check(e, card_mask);

		return;
	}

	for (std::size_t i{first}; i < deck::standard.size(); ++i)
		visit(e, card_mask | deck::standard[i], i + 1, card_count - 1);
}

void run(const std::string& name, const Evaluator& e) {
	hand_count = 0;
	deck_hand_count = 0;
	mismatch_count = 0;

	for (std::size_t card_count{5}; card_count <= 7; ++card_count)
		visit(e, Mask{}, 0, card_count);

	std::println(
		"{},{},{},{}",
		name,
		hand_count,
		deck_hand_count,
		mismatch_count
	);
}

int main() {
	run("standard_high", evaluator::standard_high);
	run("standard_low", evaluator::standard_low);
	run("short_deck_holdem", evaluator::short_deck_holdem);
	run("eight_or_better_low", evaluator::eight_or_better_low);
	run("regular_low", evaluator::regular_low);
}
