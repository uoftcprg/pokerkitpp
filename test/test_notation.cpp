#include <pokerkit/game.h>
#include <pokerkit/notation.h>
#include <pokerkit/state.h>
#include <pokerkit/utility.h>

#include <cassert>
#include <chrono>
#include <cmath>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace pokerkit;
using namespace std::chrono_literals;

std::vector<Mask> cards(const std::string& raw_cards) {
	std::vector<Mask> cms;

	for (auto i = 0U; i < raw_cards.size(); i += 2)
		cms.push_back(mask(to_card(raw_cards.substr(i, 2))));

	return cms;
}

void deal(State& state, const std::string& raw_cards) {
	for (auto cm : cards(raw_cards))
		state.apply_private_deal({cm});
}

template<typename F>
void assert_invalid(F f) {
	try {
		f();
	} catch (const std::invalid_argument&) {
		return;
	}

	assert(false);
}

void test_record() {
	NoLimitTexasHoldem g{false, 0, {1, 2}, 2};
	auto s = g(100, 2);

	assert(!s.record() && s.operations().empty());

	s.apply_private_deal(cards("AcAd"));

	assert(s.operations().empty());

	s = g(100, 2, true);
	s.apply_private_deal(cards("AcAd"));
	s.apply_private_deal(cards("KcKd"));
	s.apply_raise_to(6);
	s.apply_fold();

	const auto& os = s.operations();

	assert(s.record() && os.size() == 6);
	assert(os[0].action == Action::private_deal);
	assert(os[0].player_index == 0 && os[0].card_mask == cards("Ac")[0]);
	assert(os[3].player_index == 1 && os[3].card_mask == cards("Kd")[0]);
	assert(os[4].action == Action::raise_to && os[4].amount == 6);
	assert(os[5].action == Action::fold && os[5].player_index == 0);

	s = g(100, 2, true);

	assert(s.operations().empty());

	FixedLimitBadugi b{true, 0, {1, 2}, 2, 4};
	std::mt19937_64 rng{0};
	auto t = b(100, 2, rng, true);

	assert(t.operations().size() == 8);
	assert(t.operations()[7].action == Action::private_deal);
}

void test_no_limit_texas_holdem() {
	NoLimitTexasHoldem g{false, 500, {1000, 2000}, 2000};
	auto s = g({1125600, 2000000, 553500}, 3, true);

	s.apply_private_deal(cards("Ac2d"));
	s.apply_private_deal(cards("5h7s"));
	s.apply_private_deal(cards("7h6h"));
	s.apply_raise_to(7000);
	s.apply_raise_to(23000);
	s.apply_fold();
	s.apply_call();
	s.apply_public_deal(cards("Jc3d5c"));
	s.apply_raise_to(35000);
	s.apply_call();
	s.apply_public_deal(cards("4h"));
	s.apply_raise_to(90000);
	s.apply_raise_to(232600);
	s.apply_raise_to(1067100);
	s.apply_call();
	s.apply_public_deal(cards("Jh"));

	auto hh = HandHistory::from_game_state(g, s);

	assert(hh.variant == "NT" && !hh.small_bet && hh.min_bet == 2000);
	assert(!hh.max_completion_betting_or_raising_count);
	assert((hh.actions == std::vector<std::string>{
		"d dh p1 Ac2d",
		"d dh p2 5h7s",
		"d dh p3 7h6h",
		"p3 cbr 7000",
		"p1 cbr 23000",
		"p2 f",
		"p3 cc",
		"d db Jc3d5c",
		"p1 cbr 35000",
		"p3 cc",
		"d db 4h",
		"p1 cbr 90000",
		"p3 cbr 232600",
		"p1 cbr 1067100",
		"p3 cc",
		"p1 sm Ac2d",
		"p3 sm 7h6h",
		"d db Jh",
	}));

	hh.event = "Million Dollar Cash Game";
	hh.year = 2009;
	hh.players = {"Phil Ivey", "Patrik Antonius", "Tom Dwan"};

	assert(
		hh.dumps()
		== "variant = 'NT'\n"
		"ante_trimming_status = false\n"
		"antes = [500, 500, 500]\n"
		"blinds_or_straddles = [1000, 2000, 0]\n"
		"min_bet = 2000\n"
		"starting_stacks = [1125600, 2000000, 553500]\n"
		"actions = ['d dh p1 Ac2d', 'd dh p2 5h7s', 'd dh p3 7h6h',"
		" 'p3 cbr 7000', 'p1 cbr 23000', 'p2 f', 'p3 cc',"
		" 'd db Jc3d5c', 'p1 cbr 35000', 'p3 cc', 'd db 4h',"
		" 'p1 cbr 90000', 'p3 cbr 232600', 'p1 cbr 1067100', 'p3 cc',"
		" 'p1 sm Ac2d', 'p3 sm 7h6h', 'd db Jh']\n"
		"event = 'Million Dollar Cash Game'\n"
		"year = 2009\n"
		"players = ['Phil Ivey', 'Patrik Antonius', 'Tom Dwan']"
	);
}

void test_fixed_limit_deuce_to_seven_lowball_triple_draw() {
	FixedLimitDeuceToSevenLowballTripleDraw g{
		false,
		0,
		{75000, 150000},
		150000,
		300000,
	};
	auto s = g({1180000, 4340000, 5910000, 10765000}, 4, true);
	std::vector<std::string> as{
		"d dh p1 7h6c4c3d2c",
		"d dh p2 KhKdJcJd9c",
		"d dh p3 QhQdTcTd8c",
		"d dh p4 AsQs6s5c3c",
		"p3 f",
		"p4 cbr 300000",
		"p1 cbr 450000",
		"p2 f",
		"p4 cc",
		"p1 sd",
	};

	s.apply_private_deal(cards("7h6c4c3d2c"));
	s.apply_private_deal(cards("KhKdJcJd9c"));
	s.apply_private_deal(cards("QhQdTcTd8c"));
	s.apply_private_deal(cards("AsQs6s5c3c"));
	s.apply_fold();
	s.apply_raise_to(300000);
	s.apply_raise_to(450000);
	s.apply_fold();
	s.apply_call();
	s.apply_draw();

	assert(HandHistory::from_game_state(g, s).actions == as);

	s.apply_draw(cards("AsQs"));
	s.apply_private_deal(cards("2hQh"));
	s.apply_raise_to(150000);
	s.apply_call();
	s.apply_draw();
	s.apply_draw(cards("Qh"));
	s.apply_private_deal(cards("4d"));
	s.apply_raise_to(300000);
	s.apply_call();
	s.apply_draw();
	s.apply_draw(cards("6s"));
	s.apply_private_deal(cards("7c"));
	s.apply_raise_to(280000);
	s.apply_call();

	auto hh = HandHistory::from_game_state(g, s);

	as.insert(as.end(), {
		"p4 sd AsQs",
		"d dh p4 2hQh",
		"p1 cbr 150000",
		"p4 cc",
		"p1 sd",
		"p4 sd Qh",
		"d dh p4 4d",
		"p1 cbr 300000",
		"p4 cc",
		"p1 sd",
		"p4 sd 6s",
		"d dh p4 7c",
		"p1 cbr 280000",
		"p4 cc",
		"p1 sm 7h6c4c3d2c",
		"p4 sm 5c3c2h4d7c",
	});

	assert(hh.variant == "F2L3D" && hh.actions == as);
	assert(hh.small_bet == 150000 && hh.big_bet == 300000);
	assert((
		s.stacks() == std::vector<Chip>{0, 4190000, 5910000, 12095000}
	));
}

void test_fixed_limit_badugi() {
	FixedLimitBadugi g{false, 0, {1, 2}, 2, 4};
	auto s = g(100, 3, true);

	s.apply_private_deal(cards("Ac2d3h4s"));
	s.apply_private_deal(cards("KcKdKhKs"));
	s.apply_private_deal(cards("5c6d7h9s"));
	s.apply_call();
	s.apply_call();
	s.apply_call();
	s.apply_draw(cards("Ac2d"));
	s.apply_private_deal(cards("QcQd"));

	auto hh = HandHistory::from_game_state(g, s);

	assert(hh.actions.back() == "p1 sd Ac2d");

	s.apply_draw();
	s.apply_draw(cards("9s"));
	s.apply_private_deal(cards("8s"));
	hh = HandHistory::from_game_state(g, s);

	assert((std::vector<std::string>{hh.actions.end() - 5, hh.actions.end()}
		== std::vector<std::string>{
			"p1 sd Ac2d",
			"p2 sd",
			"p3 sd 9s",
			"d dh p1 QcQd",
			"d dh p3 8s",
		}));
}

void test_fixed_limit_seven_card_stud() {
	FixedLimitSevenCardStud g{false, 1, 2, 4, 8};
	auto s = g({15, 100}, 2, true);

	deal(s, "AhAdKhKd2c9s");
	s.apply_bring_in();
	s.apply_call();
	deal(s, "3dTs");
	s.apply_raise_to();
	s.apply_call();
	deal(s, "4sJs");
	s.apply_raise_to();
	s.apply_call();
	deal(s, "5cQs");
	deal(s, "Qh2d");

	auto hh = HandHistory::from_game_state(g, s);

	assert(hh.variant == "F7S" && hh.bring_in == 2);
	assert((hh.actions == std::vector<std::string>{
		"d dh p1 AhKh2c",
		"d dh p2 AdKd9s",
		"p1 pb",
		"p2 cc",
		"d dh p1 3d",
		"d dh p2 Ts",
		"p2 cbr 4",
		"p1 cc",
		"d dh p1 4s",
		"d dh p2 Js",
		"p2 cbr 8",
		"p1 cc",
		"p1 sm AhKh2c3d4s",
		"p2 sm AdKd9sTsJs",
		"d dh p1 5c",
		"d dh p2 Qs",
		"d dh p1 Qh",
		"d dh p2 2d",
		"p1 sm AhKh2c3d4s5cQh",
		"p2 sm AdKd9sTsJsQs2d",
	}));
	assert((s.stacks() == std::vector<Chip>{0, 115}));
}

void test_heads_up_fixed_limit_texas_holdem() {
	HeadsUpFixedLimitTexasHoldem g{false, 0, {1, 2}, 2, 4};
	auto s = g(100, 2, true);

	s.apply_private_deal(cards("AcAd"));
	s.apply_private_deal(cards("KcKd"));

	for (auto i = 0; i < 6; ++i)
		s.apply_raise_to();

	s.apply_fold();

	auto hh = HandHistory::from_game_state(g, s);

	assert(hh.variant == "FT");
	assert(std::isinf(*hh.max_completion_betting_or_raising_count));
	assert(hh.dumps().contains(
		"\nmax_completion_betting_or_raising_count = inf\n"
	));
	assert(hh.actions.back() == "p2 f");
}

void test_rules() {
	FixedLimitSevenCardStud g{false, 1, 1, 2, 4, true, false, true};
	auto s = g(50, 2, true);
	auto hh = HandHistory::from_game_state(g, s);

	assert(hh.open_pair_big_betting_status == true);
	assert(!hh.full_blind_or_straddle_status);
	assert(hh.pot_limit_overbetting_status == true);
	assert(hh.actions.empty());
	assert(
		hh.dumps()
		== "variant = 'F7S'\n"
		"ante_trimming_status = false\n"
		"open_pair_big_betting_status = true\n"
		"pot_limit_overbetting_status = true\n"
		"antes = [1, 1]\n"
		"bring_in = 1\n"
		"small_bet = 2\n"
		"big_bet = 4\n"
		"starting_stacks = [50, 50]\n"
		"actions = []"
	);

	Poker p{
		false,
		Limit::fixed,
		g.streets,
		deck::standard,
		{evaluator::standard_high},
		0,
		0,
		1,
		false,
		false,
		false,
	};
	auto t = p(50, 2, true);

	assert(HandHistory::from_game_state(p, t).variant == "F7S");
}

void test_dumps() {
	HandHistory hh;

	hh.variant = "NT";
	hh.antes = {0, 0};
	hh.blinds_or_straddles = std::vector<Chip>{1, 2};
	hh.small_bet = 2;
	hh.min_bet = 2;
	hh.starting_stacks = {200, 200};
	hh.actions = {"d dh p1 AcAd", "d dh p2 KcKd", "p2 f"};
	hh.author = "Conor O'Neil";
	hh.event = "Line\nBreak \"Event\"";
	hh.url = "https://example.com";
	hh.city = "Las Vegas";
	hh.time = 12h + 54min + 53s;
	hh.time_zone = "America/Los_Angeles";
	hh.time_zone_abbreviation = "PDT";
	hh.day = 1;
	hh.month = 7;
	hh.year = 2009;
	hh.hand = 3018486236LL;
	hh.level = 12;
	hh.seats = std::vector<int>{5, 7};
	hh.seat_count = 9;
	hh.table = "DIANA DR";
	hh.players = {"Alice", ""};
	hh.finishing_stacks = std::vector<Chip>{201, 199};
	hh.winnings = std::vector<Chip>{3, 0};
	hh.currency = "USD";
	hh.currency_symbol = "$";
	hh.time_limit = 30.5;
	hh.time_banks = std::vector<double>{60, 90.5};
	hh.user_defined_fields = {
		{"_sponsors", "['', 'GGPoker']"},
		{"_odd key", "1"},
	};

	assert(
		hh.dumps()
		== "variant = 'NT'\n"
		"ante_trimming_status = false\n"
		"antes = [0, 0]\n"
		"blinds_or_straddles = [1, 2]\n"
		"min_bet = 2\n"
		"starting_stacks = [200, 200]\n"
		"actions = ['d dh p1 AcAd', 'd dh p2 KcKd', 'p2 f']\n"
		"author = '''Conor O'Neil'''\n"
		"event = \"Line\\nBreak \\\"Event\\\"\"\n"
		"url = 'https://example.com'\n"
		"city = 'Las Vegas'\n"
		"time = 12:54:53\n"
		"time_zone = 'America/Los_Angeles'\n"
		"time_zone_abbreviation = 'PDT'\n"
		"day = 1\n"
		"month = 7\n"
		"year = 2009\n"
		"hand = 3018486236\n"
		"level = 12\n"
		"seats = [5, 7]\n"
		"seat_count = 9\n"
		"table = 'DIANA DR'\n"
		"players = ['Alice', '']\n"
		"finishing_stacks = [201, 199]\n"
		"winnings = [3, 0]\n"
		"currency = 'USD'\n"
		"currency_symbol = '$'\n"
		"time_limit = 30.5\n"
		"time_banks = [60, 90.5]\n"
		"_sponsors = ['', 'GGPoker']\n"
		"\"_odd key\" = 1"
	);

	std::ostringstream out;

	hh.dump(out);

	assert(out.str() == hh.dumps());

	hh.time = 24h;

	assert_invalid([&] { hh.dumps(); });

	hh.time.reset();
	hh.variant = "XX";

	assert_invalid([&] { hh.dumps(); });
}

void test_dumps_all() {
	HandHistory a;
	HandHistory b;

	a.variant = "FT";
	a.antes = {0, 0};
	a.starting_stacks = {10, 10};
	b = a;
	b.variant = "FR";
	b.bring_in = 1;

	auto s = HandHistory::dumps_all({a, b});

	assert(
		s
		== "[1]\n"
		"variant = 'FT'\n"
		"ante_trimming_status = false\n"
		"antes = [0, 0]\n"
		"starting_stacks = [10, 10]\n"
		"actions = []\n"
		"\n"
		"[2]\n"
		"variant = 'FR'\n"
		"ante_trimming_status = false\n"
		"antes = [0, 0]\n"
		"bring_in = 1\n"
		"starting_stacks = [10, 10]\n"
		"actions = []"
	);

	std::ostringstream out;

	HandHistory::dump_all({a, b}, out);

	assert(out.str() == s && HandHistory::dumps_all({}).empty());
}

void test_errors() {
	NoLimitTexasHoldem g{false, 0, {1, 2}, 2};
	auto s = g(100, 2);

	assert_invalid([&] { HandHistory::from_game_state(g, s); });

	KuhnPoker k{false};
	auto t = k(2, 2, true);

	assert_invalid([&] { HandHistory::from_game_state(k, t); });

	NoLimitRoyalHoldem r{false, 0, {1, 2}, 2};
	auto u = r(100, 2, true);

	assert_invalid([&] { HandHistory::from_game_state(r, u); });
}

int main() {
	test_record();
	test_no_limit_texas_holdem();
	test_fixed_limit_deuce_to_seven_lowball_triple_draw();
	test_fixed_limit_badugi();
	test_fixed_limit_seven_card_stud();
	test_heads_up_fixed_limit_texas_holdem();
	test_rules();
	test_dumps();
	test_dumps_all();
	test_errors();

	return 0;
}
