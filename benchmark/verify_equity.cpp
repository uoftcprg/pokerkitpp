#include <pokerkit/analysis.h>
#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <functional>
#include <print>
#include <random>
#include <string>
#include <vector>

using namespace pokerkit;

std::mt19937_64 rng;

std::size_t uniform(std::size_t n) {
	std::uniform_int_distribution<std::size_t> d{0, n - 1};

	return d(rng);
}

struct Scenario {
	std::string name;
	std::vector<Range> ranges;
	Mask board;
	std::size_t hole_count;
	std::size_t board_count;
	std::vector<Mask> deck;
	std::vector<Evaluator> evaluators;
};

std::vector<double> shares(
		const Scenario& s,
		const std::vector<Mask>& holes,
		Mask board
) {
	std::vector<double> shares(holes.size());
	std::size_t pot_count{};

	for (const auto& e : s.evaluators) {
		std::vector<Hand> hands;

		for (auto hole : holes)
			hands.push_back(e(hole, board));

		auto best = std::ranges::max(hands);

		if (!best)
			continue;

		double winner_count = std::ranges::count(hands, best);

		for (std::size_t i{}; i < holes.size(); ++i)
			if (hands[i] == best)
				shares[i] += 1 / winner_count;

		++pot_count;
	}

	assert(pot_count);

	for (auto& share : shares)
		share /= pot_count;

	return shares;
}

void choose(
		const std::vector<Mask>& cards,
		std::size_t first,
		std::size_t count,
		Mask chosen,
		const std::function<void(Mask)>& f
) {
	if (!count) {
		f(chosen);

		return;
	}

	for (std::size_t i{first}; i + count <= cards.size(); ++i)
		choose(cards, i + 1, count - 1, chosen | cards[i], f);
}

void complete(
		const Scenario& s,
		std::vector<Mask>& holes,
		std::size_t player,
		Mask deck,
		std::vector<double>& sums,
		std::vector<double>& square_sums,
		double& count
) {
	std::vector<Mask> cards;

	for (auto c : bits(deck))
		cards.push_back(c);

	if (player == holes.size()) {
		auto board_count = s.board_count - std::popcount(s.board);

		choose(cards, 0, board_count, 0, [&](Mask board) {
			auto ss = shares(s, holes, s.board | board);

			for (std::size_t i{}; i < ss.size(); ++i) {
				sums[i] += ss[i];
				square_sums[i] += ss[i] * ss[i];
			}

			++count;
		});

		return;
	}

	auto hole = holes[player];
	auto hole_count = s.hole_count - std::popcount(hole);

	choose(cards, 0, hole_count, 0, [&](Mask cards) {
		holes[player] = hole | cards;
		complete(
			s,
			holes,
			player + 1,
			deck & ~cards,
			sums,
			square_sums,
			count
		);
	});
	holes[player] = hole;
}

void exact(
		const Scenario& s,
		std::vector<double>& means,
		std::vector<double>& square_means
) {
	auto n = s.ranges.size();
	std::vector<Mask> holes(n);
	double selection_count{};
	std::function<void(std::size_t, Mask)> select = [&](
			std::size_t player,
			Mask used
	) {
		if (player == n) {
			std::vector<double> sums(n);
			std::vector<double> square_sums(n);
			double count{};

			complete(
				s,
				holes,
				0,
				mask_bits(s.deck) & ~used,
				sums,
				square_sums,
				count
			);

			for (std::size_t i{}; i < n; ++i) {
				means[i] += sums[i] / count;
				square_means[i] += square_sums[i] / count;
			}

			++selection_count;

			return;
		}

		for (auto hole : s.ranges[player])
			if (!(hole & used)) {
				holes[player] = hole;
				select(player + 1, used | hole);
			}
	};

	means.assign(n, 0);
	square_means.assign(n, 0);
	select(0, s.board);

	for (std::size_t i{}; i < n; ++i) {
		means[i] /= selection_count;
		square_means[i] /= selection_count;
	}
}

int main() {
	std::size_t sample_count{10000000};
	std::vector<Evaluator> high{evaluator::standard_high};
	std::vector<Evaluator> short_deck{evaluator::short_deck_holdem};
	Range any{0};
	std::vector<Scenario> scenarios{
		{
			"AKs vs QQ preflop",
			{parse_range("AKs"), parse_range("QQ")},
			0,
			2,
			5,
			deck::standard,
			high,
		},
		{
			"AA,KK vs AK,KQs flop",
			{parse_range("AA,KK"), parse_range("AK,KQs")},
			to_card_mask("2c7dTh"),
			2,
			5,
			deck::standard,
			high,
		},
		{
			"AhKh vs 2 random turn",
			{parse_range("AhKh"), any, any},
			to_card_mask("Qh7h2cTd"),
			2,
			5,
			deck::standard,
			high,
		},
		{
			"72o vs random turn",
			{parse_range("72o"), any},
			to_card_mask("Qh7h2cTd"),
			2,
			5,
			deck::standard,
			high,
		},
		{
			"QQ+,AK vs JJ,TT vs random turn",
			{parse_range("QQ+,AK"), parse_range("JJ,TT"), any},
			to_card_mask("Js8d3h2c"),
			2,
			5,
			deck::standard,
			high,
		},
		{
			"partial hole cards",
			{
				{to_card_mask("As")},
				parse_range("KK"),
				{to_card_mask("Kh")},
			},
			to_card_mask("2c3d4h"),
			2,
			5,
			deck::standard,
			high,
		},
		{
			"short deck",
			{parse_range("AK", ranks::short_deck_holdem), any},
			to_card_mask("Ts9s8h"),
			2,
			5,
			deck::short_deck_holdem,
			short_deck,
		},
		{
			"hi/lo stud-like",
			{{to_card_mask("As2s3d")}, {to_card_mask("KcKd8h")}},
			0,
			5,
			0,
			deck::standard,
			{
				evaluator::standard_high,
				evaluator::eight_or_better_low,
			},
		},
		{
			"omaha",
			{
				{to_card_mask("AsKsQdJd")},
				{to_card_mask("ThTc9h8c")},
			},
			to_card_mask("2s3s9d"),
			4,
			5,
			deck::standard,
			{evaluator::omaha},
		},
		{
			"leduc 3 players",
			{any, any, any},
			0,
			1,
			1,
			deck::leduc_holdem,
			{evaluator::leduc_holdem},
		},
		{
			"kuhn 3 players",
			{any, any, any},
			0,
			1,
			0,
			deck::kuhn_poker,
			{evaluator::kuhn_poker},
		},
		{
			"mixed entry sizes",
			{
				{
					to_card_mask("As"),
					to_card_mask("KhQh"),
					to_card_mask("Jd"),
				},
				parse_range("TT"),
			},
			to_card_mask("9c8d2h3s"),
			2,
			5,
			deck::standard,
			high,
		},
		{
			"mixed with off-deck",
			{
				{to_card_mask("AsKs"), to_card_mask("AhKh")},
				{to_card_mask("Qs"), to_card_mask("QhJh")},
			},
			to_card_mask("Ts9s8c"),
			2,
			5,
			deck::short_deck_holdem,
			short_deck,
		},
		{
			"board outside deck",
			{parse_range("AhKh"), any},
			to_card_mask("2c3c"),
			2,
			5,
			deck::short_deck_holdem,
			short_deck,
		},
	};
	double worst{};

	for (const auto& s : scenarios) {
		std::vector<double> means;
		std::vector<double> square_means;

		exact(s, means, square_means);

		for (std::size_t path{}; path < 2; ++path) {
			rng.seed(12345U + path);

			auto equities = path
				? calculate_equities(
					s.ranges,
					s.board,
					s.hole_count,
					s.board_count,
					s.deck,
					s.evaluators,
					sample_count,
					uniform
				)
				: calculate_equities(
					s.ranges,
					s.board,
					s.hole_count,
					s.board_count,
					s.deck,
					s.evaluators,
					sample_count,
					rng
				);

			std::print(
				"{:<34} {}",
				s.name,
				path ? "random   " : "generator"
			);

			for (std::size_t i{}; i < equities.size(); ++i) {
				auto variance =
					square_means[i] - means[i] * means[i];
				auto error = std::sqrt(
					std::max(variance, 0.0) / sample_count
				);
				auto z = error > 0
					? (equities[i] - means[i]) / error
					: (equities[i] == means[i] ? 0.0 : 1e9);

				worst = std::max(worst, std::abs(z));
				std::print(
					"  {:.6f}/{:.6f} z={:+.2f}",
					equities[i],
					means[i],
					z
				);
			}

			std::println();
		}
	}

	std::println("worst |z| = {:.2f}", worst);

	return worst > 4.5;
}
