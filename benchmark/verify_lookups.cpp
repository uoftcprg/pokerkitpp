#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <cstddef>
#include <print>

using namespace pokerkit;

void visit(Mask card_mask, std::size_t first, std::size_t card_count) {
	if (!card_count) {
		std::print("{}", card_mask);

		for (auto l : {
				&lookup::standard,
				&lookup::standard2,
				&lookup::short_deck_holdem,
				&lookup::eight_or_better,
				&lookup::regular,
				&lookup::badugi,
				&lookup::standard_badugi,
				&lookup::kuhn_poker,
				&lookup::leduc_holdem,
				&lookup::rhode_island_holdem,
				&lookup::numeral211_holdem,
		}) {
			if (auto value = l->find(card_mask))
				std::print(" {}", *value);
			else
				std::print(" -");
		}

		std::println();

		return;
	}

	for (std::size_t i{first}; i < deck::standard.size(); ++i)
		visit(card_mask | deck::standard[i], i + 1, card_count - 1);
}

int main() {
	for (std::size_t card_count{1}; card_count <= 5; ++card_count)
		visit(Mask{}, 0, card_count);
}
