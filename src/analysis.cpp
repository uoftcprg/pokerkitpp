#include <pokerkit/analysis.h>

#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <immintrin.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <ranges>
#include <span>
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

	namespace {
		using Generator = std::function<std::uint64_t()>;
		using Bound = std::function<std::size_t(std::size_t)>;

		class Uniform {
			static constexpr unsigned long long limit{1ULL << 52};
			const Generator& generator;
			std::array<std::uint64_t, 64> words;
			std::size_t index;
			unsigned long long word;
			unsigned long long product;
			bool valid;

			std::uint64_t next();
			bool check() const;
		public:
			Uniform(const Generator& generator) :
					generator{generator},
					words{},
					index{words.size()},
					word{},
					product{},
					valid{} {
			}

			void begin();
			std::size_t operator()(std::size_t n);
			bool end() const;
		};

		class Bounded {
			const Bound& random;
		public:
			Bounded(const Bound& random) : random{random} {
			}

			void begin() {
			}

			std::size_t operator()(std::size_t n) {
				return random(n);
			}

			bool end() const {
				return true;
			}
		};

		struct Entry {
			Mask card_mask;
			Mask tally;
		};

		class Dealer {
			const std::size_t hole_dealing_count;
			const Mask board_card_mask;
			const Mask deck_card_mask;
			std::vector<std::vector<Entry>> ranges;
			std::vector<std::size_t> variables;
			std::vector<std::size_t> actives;
			std::vector<Entry> holes;
			std::array<std::uint8_t, 64> cards;
			std::array<std::uint8_t, 64> positions;
			std::array<Mask, 64> increments;
			std::size_t size;
			std::size_t demand;
			bool check;
			bool split;
			Mask base;

			std::size_t need(Mask card_mask) const;
			bool enough() const;
		public:
			Dealer(
				const std::vector<Range>& hole_ranges,
				Mask board_card_mask,
				std::size_t hole_dealing_count,
				std::size_t board_dealing_count,
				const std::vector<Mask>& deck
			);

			void prepare(const Table& table);
			void fill(std::span<Entry> hands) const;
			template<typename Random> void operator()(
				Random& random,
				std::span<Entry> hands,
				std::span<Entry> boards
			);
		};
	}

	inline std::uint64_t Uniform::next() {
		if (index == words.size()) [[unlikely]] {
			for (auto& w : words)
				w = generator();

			index = 0;
		}

		return words[index++];
	}

	inline bool Uniform::check() const {
		return word >= product || word >= -product % product;
	}

	inline void Uniform::begin() {
		word = next();
		product = 1;
		valid = true;
	}

	inline std::size_t Uniform::operator()(std::size_t n) {
		unsigned long long h;
		auto p = _mulx_u64(product, n, &h);

		if (h || p > limit) [[unlikely]] {
			valid = valid && check();
			word = next();
			p = n;
		}

		word = _mulx_u64(word, n, &h);
		product = p;

		return h;
	}

	inline bool Uniform::end() const {
		return valid && check();
	}

	inline std::size_t Dealer::need(Mask card_mask) const {
		auto k = hole_dealing_count - card_count(card_mask);

		return k + card_count(card_mask & deck_card_mask);
	}

	inline bool Dealer::enough() const {
		auto k = demand;

		for (const auto& h : holes)
			k += need(h.card_mask);

		return card_count(deck_card_mask) >= k;
	}

	Dealer::Dealer(
			const std::vector<Range>& hole_ranges,
			Mask board_card_mask,
			std::size_t hole_dealing_count,
			std::size_t board_dealing_count,
			const std::vector<Mask>& deck
	) :
			hole_dealing_count{hole_dealing_count},
			board_card_mask{board_card_mask},
			deck_card_mask{mask_bits(deck) & ~board_card_mask},
			ranges(hole_ranges.size()),
			variables{},
			actives{},
			holes(hole_ranges.size()),
			cards{},
			positions{},
			increments{},
			size{},
			demand{},
			check{},
			split{},
			base{} {
		auto n = hole_ranges.size();
		auto fm = board_card_mask;
		std::vector<bool> fixed(n);
		std::size_t s{};

		demand = board_dealing_count - card_count(board_card_mask);

		for (std::size_t i{}; i < n; ++i)
			for (auto cm : hole_ranges[i])
				if (!(cm & board_card_mask))
					ranges[i].push_back({cm, {}});

		for (auto changed = true; changed;) {
			changed = false;

			for (std::size_t i{}; i < n; ++i) {
				if (fixed[i])
					continue;

				std::erase_if(ranges[i], [&](const Entry& e) {
					return e.card_mask & fm;
				});

				if (ranges[i].size() == 1) {
					fixed[i] = changed = true;
					fm |= ranges[i][0].card_mask;
				}
			}
		}

		for (std::size_t i{}; i < n; ++i) {
			auto f = ranges[i][0].card_mask;
			auto a = !fixed[i];
			std::size_t t{};

			for (const auto& e : ranges[i]) {
				auto k = card_count(e.card_mask);

				t = std::max(t, need(e.card_mask));
				a = a || k < hole_dealing_count;
				split = split || k != card_count(f);
				split = split || need(e.card_mask) != need(f);
			}

			if (!fixed[i])
				variables.push_back(i);

			if (a)
				actives.push_back(i);

			holes[i] = ranges[i][0];
			s += t;
		}

		for (auto m = deck_card_mask & ~fm; m;) {
			auto o = std::bit_width(m) - 1;

			m ^= Mask{1} << o;
			positions[o] = static_cast<std::uint8_t>(size);
			cards[size++] = static_cast<std::uint8_t>(o);
		}

		check = card_count(deck_card_mask) < demand + s;
	}

	void Dealer::prepare(const Table& table) {
		auto z = table.tally({});

		for (std::size_t i{}; i < size; ++i) {
			auto o = cards[i];

			increments[o] = table.tally(Mask{1} << o) - z;
		}

		for (std::size_t i{}; i < ranges.size(); ++i) {
			for (auto& e : ranges[i])
				e.tally = table.tally(e.card_mask) - z;

			holes[i] = ranges[i][0];
		}

		base = table.tally(board_card_mask);
	}

	void Dealer::fill(std::span<Entry> hands) const {
		for (std::size_t i{}; i < hands.size(); i += holes.size())
			std::ranges::copy(holes, hands.begin() + i);
	}

	template<typename Random> void Dealer::operator()(
			Random& random,
			std::span<Entry> hands,
			std::span<Entry> boards
	) {
		auto n = holes.size();
		auto redeal = false;
		Mask um{};

		for (std::size_t i{}; i < boards.size();) {
			if (!redeal) {
				auto j = variables.begin();

				um = {};
				random.begin();

				for (; j != variables.end(); ++j) {
					const auto& r = ranges[*j];
					const auto& e = r[random(r.size())];

					if (e.card_mask & um)
						break;

					um |= e.card_mask;
					holes[*j] = e;
				}

				if (j != variables.end())
					continue;
				else if (split && !random.end())
					continue;
				else if (check && !enough()) {
					if (split || random.end())
						throw std::invalid_argument{
							"not enough cards"
						};

					continue;
				}
			}

			if (split)
				random.begin();

			auto cs = cards;
			auto z = size;
			auto draw = [&] {
				auto j = random(z);
				auto o = cs[j];

				cs[j] = cs[--z];

				return o;
			};

			for (auto m = um & deck_card_mask; m; m &= m - 1)
				cs[positions[std::countr_zero(m)]] = cs[--z];

			for (auto j : actives) {
				auto [h, t] = holes[j];
				auto k = card_count(h);

				for (; k < hole_dealing_count; ++k) {
					auto o = draw();

					h |= Mask{1} << o;
					t += increments[o];
				}

				hands[i * n + j] = {h, t};
			}

			auto bm = board_card_mask;
			auto bt = base;

			for (auto k = demand; k; --k) {
				auto o = draw();

				bm |= Mask{1} << o;
				bt += increments[o];
			}

			auto done = random.end();

			boards[i] = {bm, bt};
			i += done;
			redeal = split && !done;
		}
	}

	template<bool Low, typename Random> static void simulate(
			const Table& table,
			Dealer& dealer,
			std::size_t sample_count,
			Random& random,
			std::vector<double>& equities
	) {
		constexpr auto none = std::numeric_limits<Value>::min();
		constexpr std::size_t width{64};
		auto n = equities.size();
		std::vector<Entry> hs(width * n);
		std::vector<Entry> bs(width);
		std::vector<Value> vs(n);
		std::vector<std::size_t> ws(n);
		auto tie = [&](Value v, std::size_t w) {
			for (std::size_t i{}; i < n; ++i)
				if (vs[i] == v)
					equities[i] += 1.0 / w;
		};

		dealer.fill(hs);

		for (std::size_t i{}; i < sample_count; ++i) {
			auto j = i % width;
			auto v = none;
			std::size_t w{};
			std::size_t l{};

			if (!j) {
				auto m = std::min(width, sample_count - i);

				dealer(random, hs, {bs.begin(), m});
			}

			auto [bm, bt] = bs[j];

			for (std::size_t k{}; k < n; ++k) {
				auto [h, t] = hs[j * n + k];
				auto e = table.evaluate<Low>(h | bm, t + bt);

				vs[k] = e ? *e : none;
				v = std::max(v, vs[k]);
			}

			if (v == none)
				throw std::invalid_argument{
					"no qualifying hands"
				};

			for (std::size_t k{}; k < n; ++k) {
				w += vs[k] == v;
				l = vs[k] == v ? k : l;
			}

			if (w == 1)
				++ws[l];
			else
				tie(v, w);
		}

		for (std::size_t i{}; i < n; ++i)
			equities[i] += ws[i];
	}

	template<typename Random> static void simulate(
			const std::vector<Evaluator>& evaluators,
			Dealer& dealer,
			std::size_t sample_count,
			Random& random,
			std::vector<double>& equities
	) {
		auto n = equities.size();
		std::vector<Entry> es(n);
		std::vector<Mask> cms(n);
		std::vector<Hand> hs(n);
		std::vector<double> ss(n);
		Entry b;

		dealer.fill(es);

		for (std::size_t i{}; i < sample_count; ++i) {
			dealer(random, es, {&b, 1});

			for (std::size_t j{}; j < n; ++j)
				cms[j] = es[j].card_mask;

			auto q = share(evaluators, cms, b.card_mask, hs, ss);

			for (std::size_t j{}; j < n; ++j)
				equities[j] += ss[j] / q;
		}
	}

	template<typename Random> static std::vector<double> estimate(
			const std::vector<Range>& hole_ranges,
			Mask board_card_mask,
			std::size_t hole_dealing_count,
			std::size_t board_dealing_count,
			const std::vector<Mask>& deck,
			const std::vector<Evaluator>& evaluators,
			std::size_t sample_count,
			Random random
	) {
		const auto& rs = hole_ranges;
		const auto& vs = evaluators;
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

		Dealer d{
			rs,
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
		};
		const Table* t{};

		if (vs.size() == 1)
			if (vs[0].combination == Combination::standard)
				t = vs[0].table;

		if (!t)
			simulate(vs, d, sample_count, random, es);
		else if (d.prepare(*t); vs[0].low)
			simulate<true>(*t, d, sample_count, random, es);
		else
			simulate<false>(*t, d, sample_count, random, es);

		for (auto& e : es)
			e /= sample_count;

		return es;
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
		return estimate(
			hole_ranges,
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			Bounded{random}
		);
	}

	std::vector<double> calculate_equities(
			const std::vector<Range>& hole_ranges,
			Mask board_card_mask,
			std::size_t hole_dealing_count,
			std::size_t board_dealing_count,
			const std::vector<Mask>& deck,
			const std::vector<Evaluator>& evaluators,
			std::size_t sample_count,
			const std::function<std::uint64_t()>& generator
	) {
		return estimate(
			hole_ranges,
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			Uniform{generator}
		);
	}

	static std::vector<Range> opponents(
			std::size_t player_count,
			const Range& hole_range
	) {
		std::vector<Range> hole_ranges(
			player_count ? player_count - 1 : 0,
			Range{0}
		);

		hole_ranges.push_back(hole_range);

		return hole_ranges;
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
		return calculate_equities(
			opponents(player_count, hole_range),
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			random
		).back();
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
			const std::function<std::uint64_t()>& generator
	) {
		return calculate_equities(
			opponents(player_count, hole_range),
			board_card_mask,
			hole_dealing_count,
			board_dealing_count,
			deck,
			evaluators,
			sample_count,
			generator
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
