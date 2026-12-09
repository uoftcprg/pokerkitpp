#include <pokerkit/game.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <print>
#include <random>
#include <vector>

using namespace pokerkit;

std::size_t play(std::size_t hand_count, std::mt19937_64& rng) {
	NoLimitTexasHoldem game{true, 0, {1, 2}, 2};
	std::uniform_real_distribution<double> random;
	std::vector<Chip> amounts;
	std::size_t action_count{};

	for (std::size_t i{}; i < hand_count; ++i) {
		auto s = game(200, 6, rng);

		while (s.status()) {
			auto call = *s.call_amount();
			auto pot = s.bet(*s.actor()) + 2 * call + s.pot();

			amounts.clear();

			if (call)
				amounts.push_back(0);

			amounts.push_back(1);

			if (s.query_raise_to()) {
				auto min = *s.min_raise_to();
				auto max = *s.max_raise_to();

				if (min <= pot && pot < max)
					amounts.push_back(pot);

				amounts.push_back(max);
			}

			auto amount = amounts[random(rng) * amounts.size()];

			if (amount == 0)
				s.apply_fold();
			else if (amount == 1)
				s.apply_call();
			else
				s.apply_raise_to(amount);

			++action_count;
		}
	}

	return action_count;
}

int main() {
	std::size_t hand_count{200000};
	std::vector<double> times;
	std::size_t action_count{};

	for (std::size_t i{}; i < 5; ++i) {
		std::mt19937_64 rng{i};
		auto start = std::chrono::steady_clock::now();

		action_count += play(hand_count, rng);

		std::chrono::duration<double> t =
			std::chrono::steady_clock::now() - start;

		times.push_back(t.count());
	}

	std::ranges::sort(times);
	std::println(
		"NoLimitTexasHoldem,PokerKit++,6,{:.6g},{:.4g}",
		hand_count / times[2],
		action_count / 5.0 / hand_count
	);
}
