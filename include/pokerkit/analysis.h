#ifndef POKERKIT_ANALYSIS_H
#define POKERKIT_ANALYSIS_H

#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <random>
#include <span>
#include <string_view>
#include <vector>

namespace pokerkit {
	using Range = std::vector<Mask>;

	Range parse_range(
		std::string_view raw_ranges,
		std::span<const Rank> rank_order = ranks::standard
	);

	std::vector<double> calculate_equities(
		const std::vector<Range>& hole_ranges,
		Mask board_card_mask,
		std::size_t hole_dealing_count,
		std::size_t board_dealing_count,
		const std::vector<Mask>& deck,
		const std::vector<Evaluator>& evaluators,
		std::size_t sample_count,
		const std::function<std::size_t(std::size_t)>& random
	);
	std::vector<double> calculate_equities(
		const std::vector<Range>& hole_ranges,
		Mask board_card_mask,
		std::size_t hole_dealing_count,
		std::size_t board_dealing_count,
		const std::vector<Mask>& deck,
		const std::vector<Evaluator>& evaluators,
		std::size_t sample_count,
		const std::function<std::uint64_t()>& generator
	);
	template<std::uniform_random_bit_generator Generator>
	std::vector<double> calculate_equities(
		const std::vector<Range>& hole_ranges,
		Mask board_card_mask,
		std::size_t hole_dealing_count,
		std::size_t board_dealing_count,
		const std::vector<Mask>& deck,
		const std::vector<Evaluator>& evaluators,
		std::size_t sample_count,
		Generator& generator
	);

	double calculate_hand_strength(
		std::size_t player_count,
		const Range& hole_range,
		Mask board_card_mask,
		std::size_t hole_dealing_count,
		std::size_t board_dealing_count,
		const std::vector<Mask>& deck,
		const std::vector<Evaluator>& evaluators,
		std::size_t sample_count,
		const std::function<std::size_t(std::size_t)>& random
	);
	double calculate_hand_strength(
		std::size_t player_count,
		const Range& hole_range,
		Mask board_card_mask,
		std::size_t hole_dealing_count,
		std::size_t board_dealing_count,
		const std::vector<Mask>& deck,
		const std::vector<Evaluator>& evaluators,
		std::size_t sample_count,
		const std::function<std::uint64_t()>& generator
	);
	template<std::uniform_random_bit_generator Generator>
	double calculate_hand_strength(
		std::size_t player_count,
		const Range& hole_range,
		Mask board_card_mask,
		std::size_t hole_dealing_count,
		std::size_t board_dealing_count,
		const std::vector<Mask>& deck,
		const std::vector<Evaluator>& evaluators,
		std::size_t sample_count,
		Generator& generator
	);

	std::vector<double> calculate_icm(
		const std::vector<double>& payouts,
		const std::vector<double>& chips
	);

	template<std::uniform_random_bit_generator Generator>
	std::vector<double> calculate_equities(
			const std::vector<Range>& hole_ranges,
			Mask board_card_mask,
			std::size_t hole_dealing_count,
			std::size_t board_dealing_count,
			const std::vector<Mask>& deck,
			const std::vector<Evaluator>& evaluators,
			std::size_t sample_count,
			Generator& generator
	) {
		auto word = [&] {
			std::uniform_int_distribution<std::uint64_t> d;

			return d(generator);
		};

		return calculate_equities(
			hole_ranges,
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			word
		);
	}

	template<std::uniform_random_bit_generator Generator>
	double calculate_hand_strength(
			std::size_t player_count,
			const Range& hole_range,
			Mask board_card_mask,
			std::size_t hole_dealing_count,
			std::size_t board_dealing_count,
			const std::vector<Mask>& deck,
			const std::vector<Evaluator>& evaluators,
			std::size_t sample_count,
			Generator& generator
	) {
		auto word = [&] {
			std::uniform_int_distribution<std::uint64_t> d;

			return d(generator);
		};

		return calculate_hand_strength(
			player_count,
			hole_range,
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			word
		);
	}
}

#endif
