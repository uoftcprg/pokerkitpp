#include <pokerkit/analysis.h>
#include <pokerkit/game.h>
#include <pokerkit/hand.h>
#include <pokerkit/notation.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>

#include <bit>
#include <chrono>
#include <cstdint>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace nb = nanobind;

using namespace nb::literals;
using namespace pokerkit;

using Generator = std::mt19937_64;

static std::vector<Mask> parse_cards(std::string_view raw_cards) {
	std::vector<Mask> cms;

	if (raw_cards.size() % 2)
		throw nb::value_error("odd number of card characters");

	for (auto i = 0U; i < raw_cards.size(); i += 2) {
		auto r = raw_ranks.find(raw_cards[i]);
		auto s = std::string_view{"cdhs"}.find(raw_cards[i + 1]);

		if (r == std::string::npos || s == std::string_view::npos)
			throw nb::value_error("invalid card");

		cms.push_back(mask(to_card(raw_cards[i], raw_cards[i + 1])));
	}

	return cms;
}

static Mask parse_card_mask(std::string_view raw_cards) {
	return mask_bits(parse_cards(raw_cards));
}

static std::string format_cards(Mask card_mask) {
	if (card_mask >> rank_count * suit_count)
		throw nb::value_error("invalid card mask");

	return to_string(card_mask);
}

static std::string format_ranks(std::span<const Rank> rank_order) {
	std::string s;

	for (auto r : rank_order)
		s += to_char(r);

	return s;
}

static std::vector<Rank> parse_ranks(std::string_view rank_order) {
	std::vector<Rank> rs;

	for (auto c : rank_order) {
		if (raw_ranks.find(c) == std::string::npos)
			throw nb::value_error("invalid rank");

		rs.push_back(to_rank(c));
	}

	return rs;
}

static Range to_range(nb::handle range) {
	Range r;

	for (auto cm : range)
		r.push_back(nb::cast<Mask>(cm));

	return r;
}

static std::vector<double> to_values(nb::handle values) {
	std::vector<double> vs;

	for (auto v : values)
		vs.push_back(nb::cast<double>(v));

	return vs;
}

template<typename F>
static auto with_generator(Generator* generator, F f) {
	if (generator)
		return f(*generator);

	Generator g{std::random_device{}()};

	return f(g);
}

template<typename Class, typename Value>
static void bind_cards(
		Class& c,
		const char* name,
		Value (State::*f)(const std::vector<Mask>&) const
) {
	c.def(name, f, "card_masks"_a = std::vector<Mask>{});
	c.def(
		name,
		[f](const State& s, std::string_view cards) {
			return (s.*f)(parse_cards(cards));
		},
		"cards"_a
	);
}

template<typename Class>
static void bind_cards(
		Class& c,
		const char* name,
		void (State::*f)(const std::vector<Mask>&)
) {
	c.def(name, f, "card_masks"_a = std::vector<Mask>{});
	c.def(
		name,
		[f](State& s, std::string_view cards) {
			(s.*f)(parse_cards(cards));
		},
		"cards"_a
	);
}

template<typename Game, typename Class>
static void bind_calls(Class& c) {
	c.def(
		"__call__",
		[](const Game& g, const Values& s, std::size_t n, bool record) {
			return g(s, n, record);
		},
		"starting_stacks"_a,
		"player_count"_a,
		"record"_a = false
	);
	c.def(
		"__call__",
		[](
				const Game& g,
				const Values& s,
				std::size_t n,
				Generator& generator,
				bool record
		) {
			return g(s, n, generator, record);
		},
		"starting_stacks"_a,
		"player_count"_a,
		"generator"_a,
		"record"_a = false
	);
}

template<typename Game>
static void bind_fixed_limit(nb::module_& m, const char* name) {
	nb::class_<Game, Poker>(m, name)
		.def(
			nb::init<
				bool,
				const Values&,
				const Values&,
				Chip,
				Chip,
				bool,
				bool,
				bool
			>(),
			"automate"_a,
			"antes"_a,
			"blind_straddles"_a,
			"small_bet"_a,
			"big_bet"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		)
		.def_static(
			"create_state",
			&Game::create_state,
			"automate"_a,
			"antes"_a,
			"blind_straddles"_a,
			"small_bet"_a,
			"big_bet"_a,
			"starting_stacks"_a,
			"player_count"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		);
}

template<typename Game>
static void bind_unfixed_limit(nb::module_& m, const char* name) {
	nb::class_<Game, Poker>(m, name)
		.def(
			nb::init<
				bool,
				const Values&,
				const Values&,
				Chip,
				bool,
				bool,
				bool
			>(),
			"automate"_a,
			"antes"_a,
			"blind_straddles"_a,
			"min_bet"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		)
		.def_static(
			"create_state",
			&Game::create_state,
			"automate"_a,
			"antes"_a,
			"blind_straddles"_a,
			"min_bet"_a,
			"starting_stacks"_a,
			"player_count"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		);
}

template<typename Game>
static void bind_bomb_pot(nb::module_& m, const char* name) {
	nb::class_<Game, Poker>(m, name)
		.def(
			nb::init<bool, const Values&, Chip, bool, bool, bool>(),
			"automate"_a,
			"antes"_a,
			"min_bet"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		)
		.def_static(
			"create_state",
			&Game::create_state,
			"automate"_a,
			"antes"_a,
			"min_bet"_a,
			"starting_stacks"_a,
			"player_count"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		);
}

template<typename Game>
static void bind_seven_card_stud(nb::module_& m, const char* name) {
	nb::class_<Game, Poker>(m, name)
		.def(
			nb::init<
				bool,
				const Values&,
				Chip,
				Chip,
				Chip,
				bool,
				bool,
				bool
			>(),
			"automate"_a,
			"antes"_a,
			"bring_in"_a,
			"small_bet"_a,
			"big_bet"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		)
		.def_static(
			"create_state",
			&Game::create_state,
			"automate"_a,
			"antes"_a,
			"bring_in"_a,
			"small_bet"_a,
			"big_bet"_a,
			"starting_stacks"_a,
			"player_count"_a,
			"open_pair_big_bet"_a = false,
			"full_blind_straddle"_a = false,
			"pot_limit_overbet"_a = false
		);
}

template<typename Game>
static void bind_defaults(
		nb::module_& m,
		const char* name,
		Chip ante,
		Chip small_bet,
		Chip big_bet,
		Chip starting_stack
) {
	nb::class_<Game, Poker> c{m, name};

	c.def(
		nb::init<bool, const Values&, Chip, Chip, bool, bool, bool>(),
		"automate"_a,
		"antes"_a = ante,
		"small_bet"_a = small_bet,
		"big_bet"_a = big_bet,
		"open_pair_big_bet"_a = false,
		"full_blind_straddle"_a = false,
		"pot_limit_overbet"_a = false
	);
	c.def(
		"__call__",
		[](const Game& g, const Values& s, std::size_t n, bool record) {
			return g(s, n, record);
		},
		"starting_stacks"_a = starting_stack,
		"player_count"_a = 2,
		"record"_a = false
	);
	c.def(
		"__call__",
		[](
				const Game& g,
				const Values& s,
				std::size_t n,
				Generator& generator,
				bool record
		) {
			return g(s, n, generator, record);
		},
		"starting_stacks"_a,
		"player_count"_a,
		"generator"_a,
		"record"_a = false
	);
	c.def_static(
		"create_state",
		&Game::create_state,
		"automate"_a,
		"antes"_a = ante,
		"small_bet"_a = small_bet,
		"big_bet"_a = big_bet,
		"starting_stacks"_a = starting_stack,
		"player_count"_a = 2,
		"open_pair_big_bet"_a = false,
		"full_blind_straddle"_a = false,
		"pot_limit_overbet"_a = false
	);
}

static void bind_kuhn_poker(nb::module_& m) {
	nb::class_<KuhnPoker, Poker> c{m, "KuhnPoker"};

	c.def(
		nb::init<bool, const Values&, Chip, bool, bool, bool>(),
		"automate"_a,
		"antes"_a = 1,
		"bet"_a = 1,
		"open_pair_big_bet"_a = false,
		"full_blind_straddle"_a = false,
		"pot_limit_overbet"_a = false
	);
	c.def(
		"__call__",
		[](
				const KuhnPoker& g,
				const Values& s,
				std::size_t n,
				bool record
		) {
			return g(s, n, record);
		},
		"starting_stacks"_a = 2,
		"player_count"_a = 2,
		"record"_a = false
	);
	c.def(
		"__call__",
		[](
				const KuhnPoker& g,
				const Values& s,
				std::size_t n,
				Generator& generator,
				bool record
		) {
			return g(s, n, generator, record);
		},
		"starting_stacks"_a,
		"player_count"_a,
		"generator"_a,
		"record"_a = false
	);
	c.def_static(
		"create_state",
		&KuhnPoker::create_state,
		"automate"_a,
		"antes"_a = 1,
		"bet"_a = 1,
		"starting_stacks"_a = 2,
		"player_count"_a = 2,
		"open_pair_big_bet"_a = false,
		"full_blind_straddle"_a = false,
		"pot_limit_overbet"_a = false
	);
}

static nb::object to_time(const HandHistory& hand_history) {
	if (!hand_history.time)
		return nb::none();

	std::chrono::hh_mm_ss t{*hand_history.time};
	auto datetime = nb::module_::import_("datetime");

	return datetime.attr("time")(
		t.hours().count(),
		t.minutes().count(),
		t.seconds().count()
	);
}

static void from_time(HandHistory& hand_history, nb::handle time) {
	using namespace std::chrono;

	if (time.is_none()) {
		hand_history.time.reset();

		return;
	}

	auto h = nb::cast<int>(time.attr("hour"));
	auto m = nb::cast<int>(time.attr("minute"));
	auto s = nb::cast<int>(time.attr("second"));

	hand_history.time = hours{h} + minutes{m} + seconds{s};
}

static void write(nb::handle fp, const std::string& s) {
	fp.attr("write")(nb::bytes(s.data(), s.size()));
}

NB_MODULE(pokerkitpp, m) {
	m.doc() = "PokerKit but faster and in C++";

	nb::exception<Transgression>(m, "Transgression", PyExc_ValueError);

	m.def("to_card_masks", &parse_cards, "raw_cards"_a);
	m.def("to_card_mask", &parse_card_mask, "raw_cards"_a);
	m.def("to_string", &format_cards, "card_mask"_a);

	auto deck = m.def_submodule("deck");

	deck.attr("standard") = deck::standard;
	deck.attr("short_deck_holdem") = deck::short_deck_holdem;
	deck.attr("regular") = deck::regular;
	deck.attr("kuhn_poker") = deck::kuhn_poker;
	deck.attr("leduc_holdem") = deck::leduc_holdem;
	deck.attr("numeral211_holdem") = deck::numeral211_holdem;
	deck.attr("royal_poker") = deck::royal_poker;

	auto ranks = m.def_submodule("ranks");

	ranks.attr("standard") = format_ranks(ranks::standard);
	ranks.attr("short_deck_holdem") = format_ranks(
		ranks::short_deck_holdem
	);
	ranks.attr("regular") = format_ranks(ranks::regular);
	ranks.attr("eight_or_better_low") = format_ranks(
		ranks::eight_or_better_low
	);
	ranks.attr("kuhn_poker") = format_ranks(ranks::kuhn_poker);
	ranks.attr("numeral211_holdem") = format_ranks(
		ranks::numeral211_holdem
	);
	ranks.attr("royal_poker") = format_ranks(ranks::royal_poker);

	nb::enum_<Combination>(m, "Combination")
		.value("standard", Combination::standard)
		.value("greek", Combination::greek)
		.value("omaha", Combination::omaha)
		.value("badugi", Combination::badugi)
		.value("singleton", Combination::singleton);

	nb::class_<Evaluator>(m, "Evaluator")
		.def_ro("low", &Evaluator::low)
		.def_ro("combination", &Evaluator::combination)
		.def(
			"__call__",
			nb::overload_cast<Mask, Mask>(
				&Evaluator::operator(),
				nb::const_
			),
			"private_card_mask"_a,
			"public_card_mask"_a
		)
		.def(
			"__call__",
			nb::overload_cast<Mask>(
				&Evaluator::operator(),
				nb::const_
			),
			"card_mask"_a
		)
		.def("__eq__", [](const Evaluator& e, const Evaluator& f) {
			return &e.lookup == &f.lookup
				&& e.low == f.low
				&& e.combination == f.combination;
		});

	auto evaluator = m.def_submodule("evaluator");
	auto reference = nb::rv_policy::reference;
	auto add = [&](const char* name, const Evaluator& e) {
		evaluator.attr(name) = nb::cast(&e, reference);
	};

	add("standard_high", evaluator::standard_high);
	add("standard_low", evaluator::standard_low);
	add("short_deck_holdem", evaluator::short_deck_holdem);
	add("eight_or_better_low", evaluator::eight_or_better_low);
	add("regular_low", evaluator::regular_low);
	add("greek", evaluator::greek);
	add("omaha", evaluator::omaha);
	add("omaha_eight_or_better_low", evaluator::omaha_eight_or_better_low);
	add("badugi", evaluator::badugi);
	add("standard_badugi", evaluator::standard_badugi);
	add("kuhn_poker", evaluator::kuhn_poker);
	add("leduc_holdem", evaluator::leduc_holdem);
	add("rhode_island_holdem", evaluator::rhode_island_holdem);
	add("numeral211_holdem", evaluator::numeral211_holdem);

	m.def(
		"parse_range",
		[](nb::args raw_ranges, std::string_view rank_order) {
			std::string s;
			nb::set range;

			for (auto r : raw_ranges) {
				s += nb::cast<std::string_view>(r);
				s += ' ';
			}

			for (auto cm : parse_range(s, parse_ranks(rank_order)))
				range.add(cm);

			return range;
		},
		"raw_ranges"_a,
		"rank_order"_a = format_ranks(ranks::standard)
	);
	m.def(
		"calculate_equities",
		[](
				nb::iterable hole_ranges,
				Mask board_card_mask,
				std::size_t hole_dealing_count,
				std::size_t board_dealing_count,
				const std::vector<Mask>& deck,
				const std::vector<Evaluator>& evaluators,
				std::size_t sample_count,
				Generator* generator
		) {
			std::vector<Range> rs;

			for (auto r : hole_ranges)
				rs.push_back(to_range(r));

			nb::gil_scoped_release release;

			return with_generator(generator, [&](Generator& g) {
				return calculate_equities(
					rs,
					board_card_mask,
					hole_dealing_count,
					board_dealing_count,
					deck,
					evaluators,
					sample_count,
					g
				);
			});
		},
		"hole_ranges"_a,
		"board_card_mask"_a,
		"hole_dealing_count"_a,
		"board_dealing_count"_a,
		"deck"_a,
		"evaluators"_a,
		nb::kw_only(),
		"sample_count"_a,
		"generator"_a.none() = nb::none()
	);
	m.def(
		"calculate_hand_strength",
		[](
				std::size_t player_count,
				nb::iterable hole_range,
				Mask board_card_mask,
				std::size_t hole_dealing_count,
				std::size_t board_dealing_count,
				const std::vector<Mask>& deck,
				const std::vector<Evaluator>& evaluators,
				std::size_t sample_count,
				Generator* generator
		) {
			auto r = to_range(hole_range);
			nb::gil_scoped_release release;

			return with_generator(generator, [&](Generator& g) {
				return calculate_hand_strength(
					player_count,
					r,
					board_card_mask,
					hole_dealing_count,
					board_dealing_count,
					deck,
					evaluators,
					sample_count,
					g
				);
			});
		},
		"player_count"_a,
		"hole_range"_a,
		"board_card_mask"_a,
		"hole_dealing_count"_a,
		"board_dealing_count"_a,
		"deck"_a,
		"evaluators"_a,
		nb::kw_only(),
		"sample_count"_a,
		"generator"_a.none() = nb::none()
	);
	m.def(
		"calculate_icm",
		[](nb::iterable payouts, nb::iterable chips) {
			auto ps = to_values(payouts);
			auto cs = to_values(chips);
			std::vector<double> vs;
			nb::list icms;

			{
				nb::gil_scoped_release release;

				vs = calculate_icm(ps, cs);
			}

			for (auto v : vs)
				icms.append(v);

			return nb::tuple(icms);
		},
		"payouts"_a,
		"chips"_a
	);

	nb::enum_<Open>(m, "Open")
		.value("position", Open::position)
		.value("low_card", Open::low_card)
		.value("high_card", Open::high_card)
		.value("low_hand", Open::low_hand)
		.value("high_hand", Open::high_hand)
		.value(
			"high_hand_then_high_card",
			Open::high_hand_then_high_card
		);

	nb::enum_<Face>(m, "Face")
		.value("up", Face::up)
		.value("down", Face::down);

	nb::enum_<Limit>(m, "Limit")
		.value("fixed", Limit::fixed)
		.value("pot", Limit::pot)
		.value("no", Limit::no);

	nb::enum_<Action>(m, "Action")
		.value("private_deal", Action::private_deal)
		.value("public_deal", Action::public_deal)
		.value("draw", Action::draw)
		.value("fold", Action::fold)
		.value("call", Action::call)
		.value("bring_in", Action::bring_in)
		.value("raise_to", Action::raise_to);

	nb::class_<Street>(m, "Street")
		.def(
			nb::init<
				std::vector<Face>,
				std::size_t,
				bool,
				Open,
				Chip,
				std::optional<std::size_t>
			>(),
			"private_deal_faces"_a,
			"public_deal_count"_a,
			"draw"_a,
			"open"_a,
			"min_bet_raise"_a,
			"max_bet_raise_count"_a = nb::none()
		)
		.def_ro("private_deal_faces", &Street::private_deal_faces)
		.def_ro("public_deal_count", &Street::public_deal_count)
		.def_ro("draw", &Street::draw)
		.def_ro("open", &Street::open)
		.def_ro("min_bet_raise", &Street::min_bet_raise)
		.def_ro("max_bet_raise_count", &Street::max_bet_raise_count);

	nb::class_<Operation>(m, "Operation")
		.def_ro("action", &Operation::action)
		.def_ro("street_index", &Operation::street_index)
		.def_ro("player_index", &Operation::player_index)
		.def_ro("card_mask", &Operation::card_mask)
		.def_ro("amount", &Operation::amount);

	nb::class_<Generator>(m, "Generator")
		.def(
			nb::init<std::uint64_t>(),
			"seed"_a = Generator::default_seed
		)
		.def("seed", [](Generator& g, std::uint64_t seed) {
			g.seed(seed);
		}, "seed"_a)
		.def("__call__", [](Generator& g) {
			return g();
		});

	nb::class_<State> state{m, "State"};

	state.attr("max_player_count") = State::max_player_count;
	state.def(
		nb::init<
			Limit,
			const std::vector<Street>&,
			const std::vector<Mask>&,
			const std::vector<Evaluator>&,
			const std::vector<Chip>&,
			const std::vector<Chip>&,
			Chip,
			const std::vector<Chip>&,
			bool,
			bool,
			bool,
			bool,
			bool
		>(),
		"limit"_a,
		"streets"_a,
		"deck"_a,
		"evaluators"_a,
		"antes"_a,
		"blind_straddles"_a,
		"bring_in"_a,
		"starting_stacks"_a,
		"automate"_a,
		"open_pair_big_bet"_a = false,
		"full_blind_straddle"_a = false,
		"pot_limit_overbet"_a = false,
		"record"_a = false
	);
	state.def("__copy__", [](const State& s) {
		return State{s};
	});
	state.def("__deepcopy__", [](const State& s, nb::handle) {
		return State{s};
	}, "memo"_a);
	state.def("limit", &State::limit);
	state.def("streets", &State::streets);
	state.def("deck", &State::deck);
	state.def("evaluators", &State::evaluators);
	state.def("antes", &State::antes);
	state.def("blind_straddles", &State::blind_straddles);
	state.def("bring_in", &State::bring_in);
	state.def("starting_stacks", &State::starting_stacks);
	state.def("automate", &State::automate);
	state.def("open_pair_big_bet", &State::open_pair_big_bet);
	state.def("full_blind_straddle", &State::full_blind_straddle);
	state.def("pot_limit_overbet", &State::pot_limit_overbet);
	state.def("record", &State::record);
	state.def("player_count", &State::player_count);
	state.def("status", nb::overload_cast<>(&State::status, nb::const_));
	state.def("street_index", &State::street_index);
	state.def(
		"status",
		nb::overload_cast<std::size_t>(&State::status, nb::const_),
		"player_index"_a
	);
	state.def("stack", &State::stack, "player_index"_a);
	state.def("bet", &State::bet, "player_index"_a);
	state.def("payoff", &State::payoff, "player_index"_a);
	state.def(
		"private_card_mask",
		&State::private_card_mask,
		"player_index"_a
	);
	state.def("up_card_mask", &State::up_card_mask, "player_index"_a);
	state.def("public_card_mask", &State::public_card_mask);
	state.def("deck_card_mask", &State::deck_card_mask);
	state.def("muck_card_mask", &State::muck_card_mask);
	state.def("pot", &State::pot);
	state.def(
		"hand",
		&State::hand,
		"player_index"_a,
		"evaluator_index"_a = 0
	);
	state.def("statuses", &State::statuses);
	state.def("stacks", &State::stacks);
	state.def("bets", &State::bets);
	state.def("payoffs", &State::payoffs);
	state.def("operations", &State::operations);
	state.def("dealee", &State::dealee);
	state.def("public_deal_count", &State::public_deal_count);
	state.def("actor", &State::actor);
	state.def("call_amount", &State::call_amount);
	state.def("bring_in_amount", &State::bring_in_amount);
	state.def("min_raise_to", &State::min_raise_to);
	state.def("max_raise_to", &State::max_raise_to);
	bind_cards(state, "verify_private_deal", &State::verify_private_deal);
	bind_cards(state, "query_private_deal", &State::query_private_deal);
	bind_cards(state, "apply_private_deal", &State::apply_private_deal);
	bind_cards(state, "verify_public_deal", &State::verify_public_deal);
	bind_cards(state, "query_public_deal", &State::query_public_deal);
	bind_cards(state, "apply_public_deal", &State::apply_public_deal);
	bind_cards(state, "verify_draw", &State::verify_draw);
	bind_cards(state, "query_draw", &State::query_draw);
	bind_cards(state, "apply_draw", &State::apply_draw);
	state.def("verify_fold", &State::verify_fold);
	state.def("query_fold", &State::query_fold);
	state.def("apply_fold", &State::apply_fold);
	state.def("verify_call", &State::verify_call);
	state.def("query_call", &State::query_call);
	state.def("apply_call", &State::apply_call);
	state.def("verify_bring_in", &State::verify_bring_in);
	state.def("query_bring_in", &State::query_bring_in);
	state.def("apply_bring_in", &State::apply_bring_in);
	state.def(
		"verify_raise_to",
		&State::verify_raise_to,
		"amount"_a = nb::none()
	);
	state.def(
		"query_raise_to",
		&State::query_raise_to,
		"amount"_a = nb::none()
	);
	state.def(
		"apply_raise_to",
		&State::apply_raise_to,
		"amount"_a = nb::none()
	);

	nb::class_<Values>(m, "Values")
		.def(nb::init<Chip>(), "value"_a)
		.def(nb::init<const std::vector<Chip>&>(), "values"_a)
		.def("__call__", &Values::operator(), "count"_a);
	nb::implicitly_convertible<Chip, Values>();
	nb::implicitly_convertible<std::vector<Chip>, Values>();

	nb::class_<Poker> poker{m, "Poker"};

	poker.def(
		nb::init<
			bool,
			Limit,
			std::vector<Street>,
			std::vector<Mask>,
			std::vector<Evaluator>,
			Values,
			Values,
			Chip,
			bool,
			bool,
			bool
		>(),
		"automate"_a,
		"limit"_a,
		"streets"_a,
		"deck"_a,
		"evaluators"_a,
		"antes"_a,
		"blind_straddles"_a,
		"bring_in"_a,
		"open_pair_big_bet"_a = false,
		"full_blind_straddle"_a = false,
		"pot_limit_overbet"_a = false
	);
	poker.def_ro("automate", &Poker::automate);
	poker.def_ro("limit", &Poker::limit);
	poker.def_ro("streets", &Poker::streets);
	poker.def_ro("deck", &Poker::deck);
	poker.def_ro("evaluators", &Poker::evaluators);
	poker.def_ro("antes", &Poker::antes);
	poker.def_ro("blind_straddles", &Poker::blind_straddles);
	poker.def_ro("bring_in", &Poker::bring_in);
	poker.def_ro("open_pair_big_bet", &Poker::open_pair_big_bet);
	poker.def_ro("full_blind_straddle", &Poker::full_blind_straddle);
	poker.def_ro("pot_limit_overbet", &Poker::pot_limit_overbet);
	poker.def("button_status", &Poker::button_status);
	poker.def("max_private_card_count", &Poker::max_private_card_count);
	poker.def("max_down_card_count", &Poker::max_down_card_count);
	poker.def("max_up_card_count", &Poker::max_up_card_count);
	poker.def("max_public_card_count", &Poker::max_public_card_count);
	poker.def("small_bet", &Poker::small_bet);
	poker.def("big_bet", &Poker::big_bet);
	poker.def("min_bet", &Poker::min_bet);
	bind_calls<Poker>(poker);

	bind_fixed_limit<FixedLimitTexasHoldem>(m, "FixedLimitTexasHoldem");
	bind_fixed_limit<HeadsUpFixedLimitTexasHoldem>(
		m,
		"HeadsUpFixedLimitTexasHoldem"
	);
	bind_unfixed_limit<NoLimitTexasHoldem>(m, "NoLimitTexasHoldem");
	bind_unfixed_limit<NoLimitRoyalHoldem>(m, "NoLimitRoyalHoldem");
	bind_unfixed_limit<NoLimitShortDeckHoldem>(m, "NoLimitShortDeckHoldem");
	bind_unfixed_limit<PotLimitOmahaHoldem>(m, "PotLimitOmahaHoldem");
	bind_fixed_limit<FixedLimitOmahaHoldemHighLowSplitEightOrBetter>(
		m,
		"FixedLimitOmahaHoldemHighLowSplitEightOrBetter"
	);
	bind_unfixed_limit<PotLimitOmahaHoldemHighLowSplitEightOrBetter>(
		m,
		"PotLimitOmahaHoldemHighLowSplitEightOrBetter"
	);
	bind_unfixed_limit<PotLimitBigOHoldemHighLowSplitEightOrBetter>(
		m,
		"PotLimitBigOHoldemHighLowSplitEightOrBetter"
	);
	bind_bomb_pot<NoLimitTexasHoldemBombPot>(
		m,
		"NoLimitTexasHoldemBombPot"
	);
	bind_bomb_pot<PotLimitOmahaHoldemBombPot>(
		m,
		"PotLimitOmahaHoldemBombPot"
	);
	bind_bomb_pot<PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot>(
		m,
		"PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot"
	);
	bind_bomb_pot<PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot>(
		m,
		"PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot"
	);
	bind_seven_card_stud<FixedLimitSevenCardStud>(
		m,
		"FixedLimitSevenCardStud"
	);
	bind_seven_card_stud<FixedLimitSevenCardStudHighLowSplitEightOrBetter>(
		m,
		"FixedLimitSevenCardStudHighLowSplitEightOrBetter"
	);
	bind_seven_card_stud<FixedLimitSevenCardStudHighLowSplitRegular>(
		m,
		"FixedLimitSevenCardStudHighLowSplitRegular"
	);
	bind_seven_card_stud<FixedLimitRazz>(m, "FixedLimitRazz");
	bind_unfixed_limit<NoLimitDeuceToSevenLowballSingleDraw>(
		m,
		"NoLimitDeuceToSevenLowballSingleDraw"
	);
	bind_unfixed_limit<NoLimitFiveCardSingleDraw>(
		m,
		"NoLimitFiveCardSingleDraw"
	);
	bind_fixed_limit<FixedLimitDeuceToSevenLowballTripleDraw>(
		m,
		"FixedLimitDeuceToSevenLowballTripleDraw"
	);
	bind_fixed_limit<FixedLimitAceToFiveLowballTripleDraw>(
		m,
		"FixedLimitAceToFiveLowballTripleDraw"
	);
	bind_fixed_limit<FixedLimitBadugi>(m, "FixedLimitBadugi");
	bind_fixed_limit<FixedLimitBadacey>(m, "FixedLimitBadacey");
	bind_kuhn_poker(m);
	bind_defaults<LeducHoldem>(m, "LeducHoldem", 1, 2, 4, 13);
	bind_defaults<RhodeIslandHoldem>(
		m,
		"RhodeIslandHoldem",
		5,
		10,
		20,
		155
	);
	bind_defaults<RoyalRhodeIslandHoldem>(
		m,
		"RoyalRhodeIslandHoldem",
		5,
		10,
		20,
		155
	);
	bind_defaults<Numeral211Holdem>(m, "Numeral211Holdem", 5, 10, 20, 205);

	nb::class_<HandHistory> hand_history{m, "HandHistory"};
	using H = HandHistory;

	hand_history.def(nb::init<>());
	hand_history.def_rw("variant", &H::variant);
	hand_history.def_rw("ante_trimming_status", &H::ante_trimming_status);
	hand_history.def_rw("starting_board_count", &H::starting_board_count);
	hand_history.def_rw(
		"max_completion_betting_or_raising_count",
		&H::max_completion_betting_or_raising_count
	);
	hand_history.def_rw(
		"open_pair_big_betting_status",
		&H::open_pair_big_betting_status
	);
	hand_history.def_rw(
		"full_blind_or_straddle_status",
		&H::full_blind_or_straddle_status
	);
	hand_history.def_rw(
		"pot_limit_overbetting_status",
		&H::pot_limit_overbetting_status
	);
	hand_history.def_rw("antes", &H::antes);
	hand_history.def_rw("blinds_or_straddles", &H::blinds_or_straddles);
	hand_history.def_rw("bring_in", &H::bring_in);
	hand_history.def_rw("small_bet", &H::small_bet);
	hand_history.def_rw("big_bet", &H::big_bet);
	hand_history.def_rw("min_bet", &H::min_bet);
	hand_history.def_rw("starting_stacks", &H::starting_stacks);
	hand_history.def_rw("actions", &H::actions);
	hand_history.def_rw("author", &H::author);
	hand_history.def_rw("event", &H::event);
	hand_history.def_rw("url", &H::url);
	hand_history.def_rw("venue", &H::venue);
	hand_history.def_rw("address", &H::address);
	hand_history.def_rw("city", &H::city);
	hand_history.def_rw("region", &H::region);
	hand_history.def_rw("postal_code", &H::postal_code);
	hand_history.def_rw("country", &H::country);
	hand_history.def_prop_rw(
		"time",
		&to_time,
		&from_time,
		nb::for_setter(nb::arg("time").none())
	);
	hand_history.def_rw("time_zone", &H::time_zone);
	hand_history.def_rw(
		"time_zone_abbreviation",
		&H::time_zone_abbreviation
	);
	hand_history.def_rw("day", &H::day);
	hand_history.def_rw("month", &H::month);
	hand_history.def_rw("year", &H::year);
	hand_history.def_rw("hand", &H::hand);
	hand_history.def_rw("level", &H::level);
	hand_history.def_rw("seats", &H::seats);
	hand_history.def_rw("seat_count", &H::seat_count);
	hand_history.def_rw("table", &H::table);
	hand_history.def_rw("players", &H::players);
	hand_history.def_rw("finishing_stacks", &H::finishing_stacks);
	hand_history.def_rw("winnings", &H::winnings);
	hand_history.def_rw("currency", &H::currency);
	hand_history.def_rw("currency_symbol", &H::currency_symbol);
	hand_history.def_rw("time_limit", &H::time_limit);
	hand_history.def_rw("time_banks", &H::time_banks);
	hand_history.def_rw("user_defined_fields", &H::user_defined_fields);
	hand_history.def_static(
		"from_game_state",
		&H::from_game_state,
		"game"_a,
		"state"_a
	);
	hand_history.def_static(
		"dumps_all",
		&H::dumps_all,
		"hand_histories"_a
	);
	hand_history.def_static(
		"dump_all",
		[](const std::vector<HandHistory>& hhs, nb::handle fp) {
			write(fp, H::dumps_all(hhs));
		},
		"hand_histories"_a,
		"fp"_a
	);
	hand_history.def("dumps", &H::dumps);
	hand_history.def("dump", [](const HandHistory& hh, nb::handle fp) {
		write(fp, hh.dumps());
	}, "fp"_a);
}
