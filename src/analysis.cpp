#include <pokerkit/analysis.h>

#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pokerkit {
	static std::size_t card_count(Mask card_mask) {
		return static_cast<std::size_t>(std::popcount(card_mask));
	}

	static Rank parse_rank(char raw_rank) {
		auto i = raw_ranks.find(raw_rank);

		if (i == std::string::npos)
			throw std::invalid_argument{"invalid rank"};

		return to_rank(i);
	}

	static Suit parse_suit(char raw_suit) {
		auto i = raw_suits.find(raw_suit);

		if (i == std::string::npos)
			throw std::invalid_argument{"invalid suit"};

		return to_suit(i);
	}

	static Mask parse_cards(std::string raw_cards) {
		auto i = raw_cards.find("10");
		Mask m{};

		while (i != std::string::npos) {
			raw_cards.replace(i, 2, "T");
			i = raw_cards.find("10", i + 1);
		}

		if (raw_cards.size() % 2)
			throw std::invalid_argument{"odd card characters"};

		for (i = 0; i < raw_cards.size(); i += 2) {
			auto r = parse_rank(raw_cards[i]);
			auto s = parse_suit(raw_cards[i + 1]);

			m |= mask(to_card(r, s));
		}

		return m;
	}

	static std::size_t rank_index(
			std::span<const Rank> rank_order,
			char raw_rank
	) {
		auto it = std::ranges::find(rank_order, parse_rank(raw_rank));

		if (it == rank_order.end())
			throw std::invalid_argument{"rank not in rank order"};

		return static_cast<std::size_t>(it - rank_order.begin());
	}

	static bool matches(
			std::string_view raw_range,
			std::string_view pattern
	) {
		return std::ranges::equal(
			raw_range,
			pattern,
			[](char c, char p) {
				return p == '.' || c == p;
			}
		);
	}

	template<typename Status> static void insert(
			Range& range,
			const std::string& raw_range,
			Status status
	) {
		const auto& s = raw_range;

		for (auto s0 : suits)
			for (auto s1 : suits)
				if (status(ordinal(s0), ordinal(s1)))
					range.push_back(
						parse_cards({
							s[0],
							to_char(s0),
							s[1],
							to_char(s1),
						})
					);
	}

	static void parse(
		Range& range,
		const std::string& raw_range,
		std::span<const Rank> rank_order
	);

	static void parse_plus(
			Range& range,
			const std::string& raw_range,
			std::span<const Rank> rank_order,
			const std::string& suffix
	) {
		const auto& s = raw_range;
		const auto& ro = rank_order;

		if (s[0] == s[1]) {
			if (ro.empty())
				throw std::invalid_argument{"empty rank order"};

			auto r = to_char(ro.back());
			auto t = s.substr(0, 2) + suffix + '-' + r + r + suffix;

			parse(range, t, ro);
		} else {
			auto i0 = rank_index(ro, s[0]);
			auto i1 = rank_index(ro, s[1]);

			if (i0 > i1)
				std::swap(i0, i1);

			for (auto i = i0; i < i1; ++i) {
				std::string t{to_char(ro[i1]), to_char(ro[i])};

				parse(range, t + suffix, ro);
			}
		}
	}

	static void parse_interval(
			Range& range,
			const std::string& raw_range,
			std::span<const Rank> rank_order,
			const std::string& suffix
	) {
		const auto& s = raw_range;
		const auto& ro = rank_order;
		auto j = 3 + suffix.size();
		auto i0 = rank_index(ro, s[0]);
		auto i1 = rank_index(ro, s[1]);
		auto i2 = rank_index(ro, s[j]);
		auto i3 = rank_index(ro, s[j + 1]);

		if (i1 + i2 != i3 + i0)
			throw std::invalid_argument{"unshifted rank interval"};

		if (i0 > i2) {
			std::swap(i0, i2);
			std::swap(i1, i3);
		}

		for (std::size_t k{}; i0 + k <= i2; ++k) {
			std::string t{to_char(ro[i0 + k]), to_char(ro[i1 + k])};

			parse(range, t + suffix, ro);
		}
	}

	static void parse(
			Range& range,
			const std::string& raw_range,
			std::span<const Rank> rank_order
	) {
		const auto& s = raw_range;
		const auto& ro = rank_order;

		if (matches(s, ".."))
			insert(range, s, [&](auto i, auto j) {
				return s[0] != s[1] || i < j;
			});
		else if (matches(s, "..s")) {
			if (s[0] != s[1])
				insert(range, s, std::equal_to{});
		} else if (matches(s, "..o")) {
			if (s[0] == s[1])
				parse(range, s.substr(0, 2), ro);
			else
				insert(range, s, std::not_equal_to{});
		} else if (matches(s, "..+"))
			parse_plus(range, s, ro, "");
		else if (matches(s, "..s+"))
			parse_plus(range, s, ro, "s");
		else if (matches(s, "..o+"))
			parse_plus(range, s, ro, "o");
		else if (matches(s, "..-.."))
			parse_interval(range, s, ro, "");
		else if (matches(s, "..s-..s"))
			parse_interval(range, s, ro, "s");
		else if (matches(s, "..o-..o"))
			parse_interval(range, s, ro, "o");
		else
			range.push_back(parse_cards(s));
	}

	static bool feasible(
			const std::vector<Range>& hole_ranges,
			std::size_t index,
			Mask card_mask
	) {
		const auto& rs = hole_ranges;

		if (index == rs.size())
			return true;

		for (auto cm : rs[index]) {
			auto m = card_mask | cm;

			if (!(cm & card_mask) && feasible(rs, index + 1, m))
				return true;
		}

		return false;
	}

	static Mask select(
			const std::vector<Range>& hole_ranges,
			Mask board_card_mask,
			const std::function<std::size_t(std::size_t)>& random,
			std::vector<Mask>& hole_card_masks
	) {
		Mask m;
		std::size_t i;

		do {
			m = board_card_mask;

			for (i = 0; i < hole_ranges.size(); ++i) {
				const auto& r = hole_ranges[i];
				auto j = r.size() > 1 ? random(r.size()) : 0;
				auto cm = r[j];

				if (cm & m)
					break;

				m |= cm;
				hole_card_masks[i] = cm;
			}
		} while (i < hole_ranges.size());

		return m;
	}

	static Mask draw(
			const std::vector<Mask>& deck,
			const std::function<std::size_t(std::size_t)>& random,
			Mask& deck_card_mask
	) {
		Mask cm;

		do
			cm = deck[random(deck.size())];
		while (!(cm & deck_card_mask));

		deck_card_mask &= ~cm;

		return cm;
	}

	static std::size_t share(
			const std::vector<Evaluator>& evaluators,
			const std::vector<Mask>& hole_card_masks,
			Mask board_card_mask,
			std::vector<Hand>& hands,
			std::vector<double>& shares
	) {
		const auto& hs = hole_card_masks;
		std::size_t q{};

		std::ranges::fill(shares, 0.0);

		for (const auto& e : evaluators) {
			Hand best;

			for (std::size_t i{}; i < hs.size(); ++i) {
				hands[i] = e(hs[i], board_card_mask);
				best = std::max(best, hands[i]);
			}

			if (!best)
				continue;

			auto w = std::ranges::count(hands, best);

			for (std::size_t i{}; i < hs.size(); ++i)
				if (hands[i] == best)
					shares[i] += 1.0 / w;

			++q;
		}

		if (!q)
			throw std::invalid_argument{"no qualifying hands"};

		return q;
	}

	static double sum(const std::vector<double>& values) {
		double s{};
		double c{};

		for (auto v : values) {
			auto t = s + v;

			c += std::abs(s) >= std::abs(v) ? s - t + v : v - t + s;
			s = t;
		}

		return c && std::isfinite(c) ? s + c : s;
	}

	Range parse_range(
			std::string_view raw_ranges,
			std::span<const Rank> rank_order
	) {
		constexpr std::string_view separators{
			",; \t\n\v\f\r\x1c\x1d\x1e\x1f",
		};
		Range range;
		std::string token;
		auto flush = [&] {
			if (!token.empty())
				parse(range, token, rank_order);

			token.clear();
		};

		for (auto c : raw_ranges)
			if (separators.contains(c))
				flush();
			else
				token += c;

		flush();
		std::ranges::sort(range);

		auto [begin, end] = std::ranges::unique(range);

		range.erase(begin, end);

		return range;
	}

	std::vector<double> calculate_equities(
			const std::vector<Range>& hole_ranges,
			Mask board_card_mask,
			std::size_t hole_dealing_count,
			std::size_t board_dealing_count,
			const std::vector<Mask>& deck,
			const std::vector<Evaluator>& evaluators,
			std::size_t sample_count,
			const std::function<std::size_t(std::size_t)>& random
	) {
		const auto& rs = hole_ranges;
		auto n = rs.size();
		auto c = card_count(board_card_mask);
		std::size_t m{};

		for (auto cm : rs | std::views::join)
			m = std::max(m, card_count(cm));

		if (c > board_dealing_count)
			throw std::invalid_argument{"too many board cards"};
		else if (m > hole_dealing_count)
			throw std::invalid_argument{"too many hole cards"};
		else if (!feasible(rs, 0, board_card_mask))
			throw std::invalid_argument{"no valid hole cards"};

		std::vector<double> es(n);

		if (!n)
			return es;
		else if (!sample_count)
			throw std::invalid_argument{"no samples"};

		auto dm = mask_bits(deck);
		std::vector<Mask> cs;
		std::vector<Mask> hs(n);
		std::vector<Hand> vs(n);
		std::vector<double> ss(n);

		for (auto b : bits(dm))
			cs.push_back(b);

		for (std::size_t i{}; i < sample_count; ++i) {
			auto um = select(rs, board_card_mask, random, hs);
			auto am = dm & ~um;
			auto bm = board_card_mask;
			auto k = board_dealing_count - c;

			for (auto h : hs)
				k += hole_dealing_count - card_count(h);

			if (card_count(am) < k)
				throw std::invalid_argument{"not enough cards"};

			for (auto& h : hs)
				while (card_count(h) < hole_dealing_count)
					h |= draw(cs, random, am);

			while (card_count(bm) < board_dealing_count)
				bm |= draw(cs, random, am);

			auto q = share(evaluators, hs, bm, vs, ss);

			for (std::size_t j{}; j < n; ++j)
				es[j] += ss[j] / q;
		}

		for (auto& e : es)
			e /= sample_count;

		return es;
	}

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
	) {
		std::vector<Range> hole_ranges(
			player_count ? player_count - 1 : 0,
			Range{0}
		);

		hole_ranges.push_back(hole_range);

		return calculate_equities(
			hole_ranges,
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			random
		).back();
	}

	std::vector<double> calculate_icm(
			const std::vector<double>& payouts,
			const std::vector<double>& chips
	) {
		auto n = chips.size();
		auto k = std::min(payouts.size(), n);
		auto c = sum(chips);
		std::size_t z = std::ranges::count_if(chips, std::identity{});
		std::vector<double> ps(n);
		std::vector<double> icms(n);
		std::vector<std::size_t> order;
		std::vector<bool> placed(n);

		if (z && !c)
			throw std::invalid_argument{"zero chip sum"};

		for (std::size_t i{}; i < n; ++i)
			ps[i] = z ? chips[i] / c : 0;

		auto visit = [&](
				auto& self,
				std::size_t z,
				double p,
				double d
		) -> void {
			auto j = order.size();

			if (j == k) {
				for (std::size_t l{}; l < k; ++l)
					icms[order[l]] += payouts[l] * p;

				return;
			} else if (z && !d)
				throw std::invalid_argument{"zero chip share"};

			for (std::size_t i{}; i < n; ++i) {
				auto e = !chips[i];
				auto q = p;
				auto t = d;

				if (placed[i] || (z && e))
					continue;
				else if (z) {
					q *= ps[i] / d;
					t -= ps[i];
				} else
					q /= n - j;

				placed[i] = true;
				order.push_back(i);
				self(self, z - !e, q, t);
				order.pop_back();
				placed[i] = false;
			}
		};

		visit(visit, z, 1, 1);

		return icms;
	}
}
