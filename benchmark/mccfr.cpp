#include <pokerkit/game.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <print>
#include <random>
#include <string>
#include <unordered_map>

using namespace pokerkit;

struct Node {
	std::string actions;
	std::array<double, 3> regrets{};
	std::array<double, 3> sums{};
};

std::unique_ptr<Poker> game;
Chip stack;
bool ranks_only;
std::mt19937_64 rng;
std::uniform_real_distribution<double> uniform;
std::unordered_map<std::string, Node> nodes;
std::size_t visit_count;

std::string card_name(Mask card_mask) {
	auto s = to_string(card_mask);

	return ranks_only ? s.substr(0, 1) : s;
}

Node& node(
		const State& s,
		std::string& history,
		std::string& board,
		Mask& board_mask
) {
	for (auto c : bits(s.public_card_mask() & ~board_mask)) {
		board += card_name(c);
		history += '/';
	}

	board_mask = s.public_card_mask();

	auto hole = card_name(s.private_card_mask(*s.actor()));
	auto& n = nodes[hole + ':' + board + ':' + history];

	if (n.actions.empty()) {
		if (s.query_fold() && *s.call_amount() > 0)
			n.actions += 'f';

		if (s.query_call())
			n.actions += 'c';

		if (s.query_raise_to())
			n.actions += 'r';
	}

	return n;
}

std::array<double, 3> strategy(const Node& n) {
	std::array<double, 3> sigma{};
	double total{};

	for (std::size_t i{}; i < n.actions.size(); ++i)
		total += std::max(n.regrets[i], 0.0);

	for (std::size_t i{}; i < n.actions.size(); ++i)
		sigma[i] = total > 0
			? std::max(n.regrets[i], 0.0) / total
			: 1.0 / n.actions.size();

	return sigma;
}

std::size_t sample(const std::array<double, 3>& q, std::size_t count) {
	auto r = uniform(rng);
	std::size_t i{};

	while (i + 1 < count && r >= q[i]) {
		r -= q[i];
		++i;
	}

	return i;
}

void apply(State& s, char action) {
	if (action == 'f')
		s.apply_fold();
	else if (action == 'c')
		s.apply_call();
	else
		s.apply_raise_to();
}

double external(
		State& s,
		std::size_t player,
		std::string history,
		std::string board,
		Mask board_mask
) {
	++visit_count;

	if (!s.status())
		return s.payoff(player);

	auto actor = *s.actor();
	auto& n = node(s, history, board, board_mask);
	auto sigma = strategy(n);
	auto count = n.actions.size();

	if (actor == player) {
		std::array<double, 3> values{};
		double value{};

		for (std::size_t i{}; i < count; ++i) {
			auto a = n.actions[i];

			if (i + 1 < count) {
				auto t = s;

				apply(t, a);
				values[i] = external(
					t,
					player,
					history + a,
					board,
					board_mask
				);
			} else {
				apply(s, a);
				values[i] = external(
					s,
					player,
					history + a,
					board,
					board_mask
				);
			}

			value += sigma[i] * values[i];
		}

		for (std::size_t i{}; i < count; ++i)
			n.regrets[i] += values[i] - value;

		return value;
	}

	for (std::size_t i{}; i < count; ++i)
		n.sums[i] += sigma[i];

	auto a = n.actions[sample(sigma, count)];

	apply(s, a);

	return external(s, player, history + a, board, board_mask);
}

double outcome(
		State& s,
		std::size_t player,
		std::string history,
		std::string board,
		Mask board_mask,
		double reach,
		double opponent_reach,
		double sample_reach
) {
	++visit_count;

	if (!s.status())
		return s.payoff(player);

	auto actor = *s.actor();
	auto& n = node(s, history, board, board_mask);
	auto sigma = strategy(n);
	auto count = n.actions.size();
	auto q = sigma;

	if (actor == player)
		for (std::size_t i{}; i < count; ++i)
			q[i] = 0.6 / count + 0.4 * sigma[i];

	auto i = sample(q, count);
	auto a = n.actions[i];

	apply(s, a);

	auto child_value = outcome(
		s,
		player,
		history + a,
		board,
		board_mask,
		actor == player ? reach * sigma[i] : reach,
		actor == player ? opponent_reach : opponent_reach * sigma[i],
		sample_reach * q[i]
	) / q[i];
	auto value = sigma[i] * child_value;

	if (actor == player) {
		auto weight = opponent_reach / sample_reach;

		for (std::size_t j{}; j < count; ++j) {
			auto regret = (j == i ? child_value : 0) - value;

			n.regrets[j] += regret * weight;
			n.sums[j] += reach * sigma[j] / sample_reach;
		}
	}

	return value;
}

double exploitability(const std::string& name, const std::string& path) {
	auto file = std::fopen(path.c_str(), "w");

	for (const auto& [key, n] : nodes) {
		std::print(file, "{} {}", key, n.actions);

		for (std::size_t i{}; i < n.actions.size(); ++i)
			std::print(file, " {}", n.sums[i]);

		std::println(file);
	}

	std::fclose(file);

	auto command = "benchmark/exploitability " + name + " < " + path;
	auto pipe = popen(command.c_str(), "r");
	double e{};

	std::fscanf(pipe, "%lf", &e);
	pclose(pipe);
	std::filesystem::remove(path);

	return e;
}

int main(int, char** argv) {
	std::string name = argv[1];
	std::string algorithm = argv[2];
	std::size_t seed = std::stoul(argv[3]);
	auto path = std::filesystem::temp_directory_path().string()
		+ "/mccfr-" + name + "-" + algorithm + "-" + argv[3] + ".txt";
	double steps_per_decade = 10;
	double timeout = 3600;

	if (name == "KuhnPoker") {
		game = std::make_unique<KuhnPoker>(true);
		stack = 2;
		ranks_only = true;
	} else if (name == "LeducHoldem") {
		game = std::make_unique<LeducHoldem>(true);
		stack = 13;
		ranks_only = true;
	} else {
		game = std::make_unique<RoyalRhodeIslandHoldem>(true);
		stack = 205;
		steps_per_decade = 5;
	}

	rng.seed(seed);

	auto checkpoint = [&](double k) {
		return 0.001 * std::pow(10.0, k / steps_per_decade);
	};
	double elapsed{};
	double k{};
	auto start = std::chrono::steady_clock::now();

	for (std::size_t t{};; ++t) {
		auto s = (*game)(stack, 2, rng);

		if (algorithm == "outcome")
			outcome(s, t % 2, "", "", 0, 1, 1, 1);
		else
			external(s, t % 2, "", "", 0);

		if (t % 16 != 15)
			continue;

		std::chrono::duration<double> d =
			std::chrono::steady_clock::now() - start;
		auto time = elapsed + d.count();

		if (time < checkpoint(k) && time < timeout)
			continue;

		while (checkpoint(k + 1) <= time)
			++k;

		std::println(
			"{},{},PokerKit++,{},{:.9g},{:.9g},{},{},{:.12g}",
			name,
			algorithm,
			seed,
			time < timeout ? checkpoint(k) : timeout,
			time,
			t + 1,
			visit_count,
			exploitability(name, path)
		);
		++k;

		if (time >= timeout)
			break;

		elapsed = time;
		start = std::chrono::steady_clock::now();
	}
}
