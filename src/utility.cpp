#include <pokerkit/utility.h>

#include <ranges>
#include <tuple>
#include <vector>

namespace pokerkit {
	namespace deck {
		static auto to_card2 =
			static_cast<Card (*)(std::tuple<Rank, Suit>)>(to_card);
		static auto mask2 = static_cast<Mask (*)(Card)>(mask);

		const std::vector<Mask> standard =
			std::views::cartesian_product(ranks::standard, suits)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
		const std::vector<Mask> short_deck_holdem =
			std::views::cartesian_product(
				ranks::short_deck_holdem,
				suits
			)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
		const std::vector<Mask> regular = std::views::cartesian_product(
				ranks::regular,
				suits
			)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
		const std::vector<Mask> kuhn_poker =
			std::views::cartesian_product(
				ranks::kuhn_poker,
				std::ranges::single_view{Suit::spade}
			)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
		const std::vector<Mask> leduc_holdem =
			std::views::cartesian_product(
				ranks::kuhn_poker,
				std::array{Suit::heart, Suit::spade}
			)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
		const std::vector<Mask> numeral211_holdem =
			std::views::cartesian_product(
				ranks::numeral211_holdem,
				suits
			)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
		const std::vector<Mask> royal_poker =
			std::views::cartesian_product(ranks::royal_poker, suits)
			| std::views::transform(to_card2)
			| std::views::transform(mask2)
			| std::ranges::to<std::vector>();
	}
}
