#include <pokerkit/notation.h>

#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <format>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace pokerkit {
	namespace {
		struct Variant {
			std::string_view code;
			bool blinds_or_straddles;
			bool bring_in;
			bool fixed;
		};

		constexpr std::array<Variant, 17> variants{{
			{"FT", true, false, true},
			{"NT", true, false, false},
			{"NS", true, false, false},
			{"PO", true, false, false},
			{"FO/8", true, false, true},
			{"PO/8", true, false, false},
			{"P5O/8", true, false, false},
			{"NTBP", false, false, false},
			{"POBP", false, false, false},
			{"POBP/8", false, false, false},
			{"P5OBP/8", false, false, false},
			{"F7S", false, true, true},
			{"F7S/8", false, true, true},
			{"FR", false, true, true},
			{"N2L1D", true, false, false},
			{"F2L3D", true, false, true},
			{"FB", true, false, true},
		}};

		struct Notator {
			using Hole = std::vector<std::pair<Mask, bool>>;

			const State& state;
			std::size_t player_count;
			std::vector<Chip> stacks;
			std::vector<Chip> bets;
			std::vector<bool> statuses;
			std::vector<Hole> holes;
			std::vector<std::vector<Mask>> deals;
			std::vector<std::size_t> counts;
			std::vector<Mask> board;
			std::vector<std::string> actions;
			std::size_t street;
			std::size_t draws;
			bool all_in;

			Notator(const State& state);

			void flush();
			void collect();
			void show();
			void finish();
			void apply(const Operation& operation);
			std::vector<std::string> operator()();
		};
	}

	static const Variant& find(std::string_view code) {
		for (const auto& v : variants)
			if (v.code == code)
				return v;

		throw std::invalid_argument{"unknown variant"};
	}

	static Poker make(std::string_view code, Chip small_bet, Chip big_bet) {
		auto s = small_bet;
		auto b = big_bet;

		if (code == "FT")
			return FixedLimitTexasHoldem{false, 0, 0, s, b};
		else if (code == "NT")
			return NoLimitTexasHoldem{false, 0, 0, s};
		else if (code == "NS")
			return NoLimitShortDeckHoldem{false, 0, 0, s};
		else if (code == "PO")
			return PotLimitOmahaHoldem{false, 0, 0, s};
		else if (code == "FO/8")
			return FixedLimitOmahaHoldemHighLowSplitEightOrBetter{
				false,
				0,
				0,
				s,
				b,
			};
		else if (code == "PO/8")
			return PotLimitOmahaHoldemHighLowSplitEightOrBetter{
				false,
				0,
				0,
				s,
			};
		else if (code == "P5O/8")
			return PotLimitBigOHoldemHighLowSplitEightOrBetter{
				false,
				0,
				0,
				s,
			};
		else if (code == "NTBP")
			return NoLimitTexasHoldemBombPot{false, 0, s};
		else if (code == "POBP")
			return PotLimitOmahaHoldemBombPot{false, 0, s};
		else if (code == "POBP/8") {
			PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot g{
				false,
				0,
				s,
			};

			return g;
		} else if (code == "P5OBP/8") {
			PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot g{
				false,
				0,
				s,
			};

			return g;
		} else if (code == "F7S")
			return FixedLimitSevenCardStud{false, 0, 0, s, b};
		else if (code == "F7S/8")
			return FixedLimitSevenCardStudHighLowSplitEightOrBetter{
				false,
				0,
				0,
				s,
				b,
			};
		else if (code == "FR")
			return FixedLimitRazz{false, 0, 0, s, b};
		else if (code == "N2L1D")
			return NoLimitDeuceToSevenLowballSingleDraw{
				false,
				0,
				0,
				s,
			};
		else if (code == "F2L3D")
			return FixedLimitDeuceToSevenLowballTripleDraw{
				false,
				0,
				0,
				s,
				b,
			};

		return FixedLimitBadugi{false, 0, 0, s, b};
	}

	static bool same(const Poker& game, const Poker& other) {
		auto street = [](const Street& s, const Street& t) {
			return s.private_deal_faces == t.private_deal_faces
				&& s.public_deal_count == t.public_deal_count
				&& s.draw == t.draw
				&& s.open == t.open
				&& s.min_bet_raise == t.min_bet_raise;
		};
		auto evaluator = [](const Evaluator& e, const Evaluator& f) {
			return &e.lookup == &f.lookup
				&& e.low == f.low
				&& e.combination == f.combination;
		};

		return game.limit == other.limit
			&& game.deck == other.deck
			&& std::ranges::equal(
				game.streets,
				other.streets,
				street
			)
			&& std::ranges::equal(
				game.evaluators,
				other.evaluators,
				evaluator
			);
	}

	static const Variant& detect(const Poker& game) {
		auto s = game.small_bet();
		auto b = game.big_bet();

		for (const auto& v : variants)
			if (same(game, make(v.code, s, b)))
				return v;

		throw std::invalid_argument{"no variant for the game"};
	}

	static std::string cards(const std::vector<Mask>& card_masks) {
		std::string s;

		for (auto cm : card_masks)
			s += to_string(cm);

		return s;
	}

	static std::string player(std::size_t player_index) {
		return "p" + std::to_string(player_index + 1);
	}

	Notator::Notator(const State& state) :
			state{state},
			player_count{state.player_count()},
			stacks(player_count),
			bets(player_count),
			statuses(player_count, true),
			holes(player_count),
			deals(player_count),
			counts(player_count),
			board{},
			actions{},
			street{},
			draws{},
			all_in{} {
		const auto& as = state.antes();
		const auto& bs = state.blind_straddles();
		const auto& ss = state.starting_stacks();
		auto n = player_count;

		for (auto i = 0U; i < n; ++i) {
			auto j = n == 2 ? 1 - i : i;
			auto ante = std::min(as[j], ss[i]);
			auto blind = std::min(bs[j], ss[i] - ante);

			stacks[i] = ss[i] - ante - blind;
			bets[i] = blind;
		}
	}

	void Notator::flush() {
		for (auto i = 0U; i < player_count; ++i)
			if (!deals[i].empty()) {
				auto a = "d dh " + player(i);

				actions.push_back(a + " " + cards(deals[i]));
				deals[i].clear();
			}

		if (!board.empty()) {
			actions.push_back("d db " + cards(board));
			board.clear();
		}
	}

	void Notator::collect() {
		Chip first{};
		Chip second{};
		std::size_t j{};

		for (auto i = 0U; i < player_count; ++i)
			if (bets[i] > first) {
				second = first;
				first = bets[i];
				j = i;
			} else if (bets[i] > second)
				second = bets[i];

		stacks[j] += first - second;
		std::ranges::fill(bets, 0);
	}

	void Notator::show() {
		for (auto i = 0U; i < player_count; ++i) {
			std::vector<Mask> cms;
			auto shown = true;

			for (auto [cm, s] : holes[i]) {
				cms.push_back(cm);
				shown = shown && s;
			}

			if (!statuses[i] || shown)
				continue;

			actions.push_back(player(i) + " sm " + cards(cms));

			for (auto& c : holes[i])
				c.second = true;
		}
	}

	void Notator::finish() {
		const auto& streets = state.streets();
		std::size_t c{};
		std::size_t k{};

		flush();

		for (auto i = 0U; i < player_count; ++i)
			if (statuses[i]) {
				++c;
				k += stacks[i] != 0;
			}

		auto draw = std::ranges::any_of(
			streets.begin() + street + 1,
			streets.end(),
			&Street::draw
		);

		if (c > 1 && !draw && k < 2)
			all_in = true;

		collect();

		if (c > 1 && (street + 1 == streets.size() || all_in))
			show();

		std::ranges::fill(counts, 0);
		draws = 0;
		++street;
	}

	void Notator::apply(const Operation& operation) {
		const auto& o = operation;
		auto i = o.player_index;
		auto& h = holes[i];
		auto a = player(i);

		switch (o.action) {
		case Action::private_deal: {
			const auto& s = state.streets()[street];
			const auto& fs = s.private_deal_faces;
			auto c = counts[i]++;
			auto up = c < fs.size() && fs[c] == Face::up;

			deals[i].push_back(o.card_mask);
			h.emplace_back(o.card_mask, up);

			break;
		}
		case Action::public_deal:
			board.push_back(o.card_mask);

			break;
		case Action::draw: {
			std::vector<Mask> cms;

			for (auto [cm, _] : h)
				if (cm & o.card_mask)
					cms.push_back(cm);

			std::erase_if(h, [&](const auto& c) {
				return c.first & o.card_mask;
			});
			a += " sd";

			if (!cms.empty())
				a += " " + cards(cms);

			actions.push_back(a);
			++draws;

			break;
		}
		case Action::fold:
			flush();
			actions.push_back(a + " f");
			statuses[i] = false;

			break;
		case Action::call:
			flush();
			actions.push_back(a + " cc");
			stacks[i] -= o.amount;
			bets[i] += o.amount;

			break;
		case Action::bring_in:
			flush();
			actions.push_back(a + " pb");
			stacks[i] -= o.amount;
			bets[i] += o.amount;

			break;
		case Action::raise_to:
			flush();
			a += " cbr " + std::to_string(o.amount);
			actions.push_back(a);
			stacks[i] -= o.amount - bets[i];
			bets[i] = o.amount;

			break;
		}
	}

	std::vector<std::string> Notator::operator()() {
		for (const auto& o : state.operations()) {
			while (street < o.street_index)
				finish();

			apply(o);
		}

		if (auto s = state.street_index()) {
			while (street < *s)
				finish();

			std::size_t c = std::ranges::count(statuses, true);

			if (state.streets()[street].draw && draws < c)
				for (auto& d : deals)
					d.clear();
		} else
			finish();

		flush();

		return std::move(actions);
	}

	static std::string basic(std::string_view value) {
		std::string s{"\""};

		for (unsigned char c : value)
			if (c == '"')
				s += "\\\"";
			else if (c == '\\')
				s += "\\\\";
			else if (c == '\n')
				s += "\\n";
			else if (c == '\t')
				s += "\\t";
			else if (c < 0x20 || c == 0x7f)
				s += std::format("\\u{:04X}", c);
			else
				s += static_cast<char>(c);

		return s + "\"";
	}

	static std::string quote(std::string_view value) {
		auto control = std::ranges::any_of(value, [](unsigned char c) {
			return c < 0x20 || c == 0x7f;
		});
		auto s = std::string{value};

		if (control)
			return basic(value);
		else if (!value.contains('\''))
			return "'" + s + "'";
		else if (
			!value.contains("''")
			&& !value.starts_with('\'')
			&& !value.ends_with('\'')
		)
			return "'''" + s + "'''";

		return basic(value);
	}

	static std::string key(std::string_view k) {
		auto bare = !k.empty() && std::ranges::all_of(k, [](char c) {
			return std::isalnum(static_cast<unsigned char>(c))
				|| c == '_'
				|| c == '-';
		});

		return bare ? std::string{k} : basic(k);
	}

	static std::string boolean(bool value) {
		return value ? "true" : "false";
	}

	static std::string number(double value) {
		if (std::isnan(value))
			return "nan";
		else if (std::isinf(value))
			return value > 0 ? "inf" : "-inf";

		return std::format("{}", value);
	}

	static std::string integer(long long value) {
		return std::to_string(value);
	}

	static std::string text(
			const std::variant<long long, std::string>& value
	) {
		if (auto v = std::get_if<long long>(&value))
			return integer(*v);

		return quote(std::get<std::string>(value));
	}

	static std::string clock(std::chrono::seconds time) {
		using namespace std::chrono_literals;

		if (time < 0s || time >= 24h)
			throw std::invalid_argument{"time not within a day"};

		std::chrono::hh_mm_ss t{time};

		return std::format(
			"{:02}:{:02}:{:02}",
			t.hours().count(),
			t.minutes().count(),
			t.seconds().count()
		);
	}

	template<typename T, typename F>
	static std::string list(const std::vector<T>& values, F f) {
		std::string s{"["};

		for (const auto& v : values) {
			if (s.size() > 1)
				s += ", ";

			s += f(v);
		}

		return s + "]";
	}

	static std::string chips(const std::vector<Chip>& values) {
		return list(values, [](Chip c) {
			return std::to_string(c);
		});
	}

	HandHistory HandHistory::from_game_state(
			const Poker& game,
			const State& state
	) {
		if (!state.record())
			throw std::invalid_argument{"state not recording"};

		const auto& v = detect(game);
		const auto& ss = state.streets();
		auto c = ss.front().max_bet_raise_count;
		auto uniform = std::ranges::all_of(ss, [&](const Street& s) {
			return s.max_bet_raise_count == c;
		});
		std::optional<std::size_t> d;
		HandHistory hh;

		if (!uniform)
			throw std::invalid_argument{"unequal max counts"};

		if (v.fixed)
			d = 5;

		hh.variant = v.code;

		if (c != d)
			hh.max_completion_betting_or_raising_count = c
				? static_cast<double>(*c)
				: std::numeric_limits<double>::infinity();

		if (state.open_pair_big_bet())
			hh.open_pair_big_betting_status = true;

		if (state.full_blind_straddle())
			hh.full_blind_or_straddle_status = true;

		if (state.pot_limit_overbet())
			hh.pot_limit_overbetting_status = true;

		hh.antes = state.antes();

		if (v.blinds_or_straddles)
			hh.blinds_or_straddles = state.blind_straddles();

		if (v.bring_in)
			hh.bring_in = state.bring_in();

		if (v.fixed) {
			hh.small_bet = game.small_bet();
			hh.big_bet = game.big_bet();
		} else
			hh.min_bet = game.min_bet();

		hh.starting_stacks = state.starting_stacks();
		hh.actions = Notator{state}();

		return hh;
	}

	std::string HandHistory::dumps_all(
			const std::vector<HandHistory>& hand_histories
	) {
		std::string s;

		for (auto i = 0U; i < hand_histories.size(); ++i) {
			if (i)
				s += "\n\n";

			s += "[" + std::to_string(i + 1) + "]\n";
			s += hand_histories[i].dumps();
		}

		return s;
	}

	void HandHistory::dump_all(
			const std::vector<HandHistory>& hand_histories,
			std::ostream& out
	) {
		out << dumps_all(hand_histories);
	}

	std::string HandHistory::dumps() const {
		const auto& v = find(variant);
		std::string s;
		auto add = [&](std::string_view k, const std::string& value) {
			if (!s.empty())
				s += "\n";

			s += key(k) + " = " + value;
		};
		auto field = [&](
				std::string_view k,
				const std::optional<std::string>& value
		) {
			if (value)
				add(k, quote(*value));
		};
		auto small = [&](std::string_view k, std::optional<int> value) {
			if (value)
				add(k, integer(*value));
		};
		auto chip = [&](std::string_view k, std::optional<Chip> value) {
			if (value)
				add(k, std::to_string(*value));
		};
		auto flag = [&](std::string_view k, std::optional<bool> value) {
			if (value)
				add(k, boolean(*value));
		};

		add("variant", quote(variant));
		add("ante_trimming_status", boolean(ante_trimming_status));

		if (starting_board_count)
			add(
				"starting_board_count",
				integer(*starting_board_count)
			);

		if (max_completion_betting_or_raising_count)
			add(
				"max_completion_betting_or_raising_count",
				number(*max_completion_betting_or_raising_count)
			);

		flag(
			"open_pair_big_betting_status",
			open_pair_big_betting_status
		);
		flag(
			"full_blind_or_straddle_status",
			full_blind_or_straddle_status
		);
		flag(
			"pot_limit_overbetting_status",
			pot_limit_overbetting_status
		);
		add("antes", chips(antes));

		if (v.blinds_or_straddles && blinds_or_straddles)
			add("blinds_or_straddles", chips(*blinds_or_straddles));

		if (v.bring_in)
			chip("bring_in", bring_in);

		if (v.fixed) {
			chip("small_bet", small_bet);
			chip("big_bet", big_bet);
		} else
			chip("min_bet", min_bet);

		add("starting_stacks", chips(starting_stacks));
		add("actions", list(actions, quote));
		field("author", author);
		field("event", event);
		field("url", url);
		field("venue", venue);
		field("address", address);
		field("city", city);
		field("region", region);
		field("postal_code", postal_code);
		field("country", country);

		if (time)
			add("time", clock(*time));

		field("time_zone", time_zone);
		field("time_zone_abbreviation", time_zone_abbreviation);
		small("day", day);
		small("month", month);
		small("year", year);

		if (hand)
			add("hand", text(*hand));

		small("level", level);

		if (seats)
			add("seats", list(*seats, integer));

		small("seat_count", seat_count);

		if (table)
			add("table", text(*table));

		if (players)
			add("players", list(*players, quote));

		if (finishing_stacks)
			add("finishing_stacks", chips(*finishing_stacks));

		if (winnings)
			add("winnings", chips(*winnings));

		field("currency", currency);
		field("currency_symbol", currency_symbol);

		if (time_limit)
			add("time_limit", number(*time_limit));

		if (time_banks)
			add("time_banks", list(*time_banks, number));

		for (const auto& [k, value] : user_defined_fields)
			add(k, value);

		return s;
	}

	void HandHistory::dump(std::ostream& out) const {
		out << dumps();
	}
}
