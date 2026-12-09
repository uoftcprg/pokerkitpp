#include <pokerkit/game.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <print>
#include <random>
#include <string>
#include <vector>

using namespace pokerkit;

std::size_t play(
		const Poker& game,
		Chip stack,
		std::size_t player_count,
		std::size_t hand_count,
		std::mt19937_64& rng
) {
	std::uniform_real_distribution<double> random;
	std::vector<Mask> cms;
	std::size_t action_count{};

	for (std::size_t i{}; i < hand_count; ++i) {
		auto s = game(stack, player_count, rng);

		while (s.status()) {
			auto r = random(rng);
			auto raise = s.query_raise_to();

			if (s.query_draw()) {
				auto m = s.private_card_mask(*s.actor());

				cms.clear();

				for (auto cm : bits(m))
					if (random(rng) < 0.2)
						cms.push_back(cm);

				s.apply_draw(cms);
			} else if (s.query_bring_in() && r < 0.5)
				s.apply_bring_in();
			else if (s.call_amount() > Chip{} && r < 0.3)
				s.apply_fold();
			else if (s.query_call() && (r < 0.8 || !raise))
				s.apply_call();
			else if (!raise)
				s.apply_bring_in();
			else if (r < 0.95)
				s.apply_raise_to();
			else
				s.apply_raise_to(s.max_raise_to());

			++action_count;
		}
	}

	return action_count;
}

void run(
		const std::string& name,
		const Poker& game,
		Chip stack,
		std::size_t player_count
) {
	std::size_t hand_count{200000};
	std::vector<double> times;
	std::size_t action_count{};

	for (std::size_t i{}; i < 5; ++i) {
		std::mt19937_64 rng{i};
		auto start = std::chrono::steady_clock::now();

		action_count +=
			play(game, stack, player_count, hand_count, rng);

		std::chrono::duration<double> t =
			std::chrono::steady_clock::now() - start;

		times.push_back(t.count());
	}

	std::ranges::sort(times);
	std::println(
		"{},PokerKit++,{},{:.6g},{:.4g}",
		name,
		player_count,
		hand_count / times[2],
		action_count / 5.0 / hand_count
	);
}

int main() {
	run(
		"FixedLimitTexasHoldem",
		FixedLimitTexasHoldem{true, 0, {1, 2}, 2, 4},
		200, 6
	);
	run(
		"HeadsUpFixedLimitTexasHoldem",
		HeadsUpFixedLimitTexasHoldem{true, 0, {1, 2}, 2, 4},
		200, 2
	);
	run(
		"NoLimitTexasHoldem",
		NoLimitTexasHoldem{true, 0, {1, 2}, 2},
		200, 6
	);
	run(
		"NoLimitRoyalHoldem",
		NoLimitRoyalHoldem{true, 0, {1, 2}, 2},
		200, 4
	);
	run(
		"NoLimitShortDeckHoldem",
		NoLimitShortDeckHoldem{true, 1, {0, 2}, 2},
		200, 6
	);
	run(
		"PotLimitOmahaHoldem",
		PotLimitOmahaHoldem{true, 0, {1, 2}, 2},
		200, 6
	);
	run(
		"FixedLimitOmahaHoldemHighLowSplitEightOrBetter",
		FixedLimitOmahaHoldemHighLowSplitEightOrBetter{
			true,
			0,
			{1, 2},
			2,
			4,
		},
		200, 6
	);
	run(
		"PotLimitOmahaHoldemHighLowSplitEightOrBetter",
		PotLimitOmahaHoldemHighLowSplitEightOrBetter{
			true,
			0,
			{1, 2},
			2,
		},
		200, 6
	);
	run(
		"PotLimitBigOHoldemHighLowSplitEightOrBetter",
		PotLimitBigOHoldemHighLowSplitEightOrBetter{true, 0, {1, 2}, 2},
		200, 6
	);
	run(
		"NoLimitTexasHoldemBombPot",
		NoLimitTexasHoldemBombPot{true, 2, 2},
		200, 6
	);
	run(
		"PotLimitOmahaHoldemBombPot",
		PotLimitOmahaHoldemBombPot{true, 2, 2},
		200, 6
	);
	run(
		"PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot",
		PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot{true, 2, 2},
		200, 6
	);
	run(
		"PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot",
		PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot{true, 2, 2},
		200, 6
	);
	run(
		"FixedLimitSevenCardStud",
		FixedLimitSevenCardStud{true, 1, 1, 2, 4},
		200, 6
	);
	run(
		"FixedLimitSevenCardStudHighLowSplitEightOrBetter",
		FixedLimitSevenCardStudHighLowSplitEightOrBetter{
			true,
			1,
			1,
			2,
			4,
		},
		200, 6
	);
	run(
		"FixedLimitSevenCardStudHighLowSplitRegular",
		FixedLimitSevenCardStudHighLowSplitRegular{true, 1, 1, 2, 4},
		200, 6
	);
	run(
		"FixedLimitRazz",
		FixedLimitRazz{true, 1, 1, 2, 4},
		200, 6
	);
	run(
		"NoLimitDeuceToSevenLowballSingleDraw",
		NoLimitDeuceToSevenLowballSingleDraw{true, 0, {1, 2}, 2},
		200, 6
	);
	run(
		"NoLimitFiveCardSingleDraw",
		NoLimitFiveCardSingleDraw{true, 0, {1, 2}, 2},
		200, 6
	);
	run(
		"FixedLimitDeuceToSevenLowballTripleDraw",
		FixedLimitDeuceToSevenLowballTripleDraw{true, 0, {1, 2}, 2, 4},
		200, 6
	);
	run(
		"FixedLimitAceToFiveLowballTripleDraw",
		FixedLimitAceToFiveLowballTripleDraw{true, 0, {1, 2}, 2, 4},
		200, 6
	);
	run(
		"FixedLimitBadugi",
		FixedLimitBadugi{true, 0, {1, 2}, 2, 4},
		200, 6
	);
	run(
		"FixedLimitBadacey",
		FixedLimitBadacey{true, 0, {1, 2}, 2, 4},
		200, 6
	);
	run("KuhnPoker", KuhnPoker{true}, 2, 2);
	run("LeducHoldem", LeducHoldem{true}, 13, 2);
	run("RhodeIslandHoldem", RhodeIslandHoldem{true}, 155, 2);
	run("RoyalRhodeIslandHoldem", RoyalRhodeIslandHoldem{true}, 155, 2);
	run("Numeral211Holdem", Numeral211Holdem{true}, 205, 2);
}
