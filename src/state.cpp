#include <pokerkit/state.h>

#include <pokerkit/lookup.h>

#include <algorithm>
#include <array>
#include <bit>
#include <functional>

namespace pokerkit {
	namespace {
		using Players = std::uint64_t;

		constexpr Players bit(std::size_t index) {
			return Players{1} << index;
		}

		constexpr std::size_t next(Players players, std::size_t index) {
			auto p = players & (~Players{} << index);

			return std::countr_zero(p ? p : players);
		}

		constexpr Mask ace_high(Mask card_mask) {
			return card_mask >> suit_count
				| (card_mask & suit_mask) << 48;
		}

		Mask combination(
				const Evaluator& evaluator,
				const std::vector<Mask>& private_card_masks,
				const std::vector<Mask>& public_card_masks,
				Value value
		) {
			const auto& l = evaluator.lookup;
			const auto& ps = private_card_masks;
			const auto& qs = public_card_masks;
			auto cms = ps;
			auto test = [&](Mask cm) {
				if (!l.test(cm))
					return false;

				auto v = l.query(cm);

				return (evaluator.low ? -v : v) == value;
			};

			cms.insert(cms.end(), qs.begin(), qs.end());

			switch (evaluator.combination) {
			case Combination::standard:
				for (auto c : combinations(cms, 5))
					if (test(mask_bits(c)))
						return mask_bits(c);

				break;
			case Combination::greek:
				for (auto c : combinations(qs, 3)) {
					auto m = mask_bits(ps) | mask_bits(c);

					if (test(m))
						return m;
				}

				break;
			case Combination::omaha:
				for (auto c : combinations(ps, 2)) {
					auto m = mask_bits(c);

					for (auto d : combinations(qs, 3))
						if (test(m | mask_bits(d)))
							return m | mask_bits(d);
				}

				break;
			case Combination::badugi:
				for (auto k = 4U; k; --k)
					for (auto c : combinations(cms, k))
						if (test(mask_bits(c)))
							return mask_bits(c);

				break;
			case Combination::singleton:
				break;
			}

			return mask_bits(cms);
		}

		const Lookup high_hand_opening_lookup = Lookup{ranks::standard}
			.insert_multisets({{1, 1}}, {1})
			.insert_multisets({{1, 2}}, {1, 2})
			.insert_multisets({{1, 3}}, {1, 2, 3})
			.insert_multisets({{1, 4}}, {1, 2, 3, 4})
			.insert_multisets({{2, 1}}, {2})
			.insert_multisets({{2, 1}, {1, 1}}, {2, 3})
			.insert_multisets({{2, 1}, {1, 2}}, {2, 3, 4})
			.insert_multisets({{2, 2}}, {2, 3, 4})
			.insert_multisets({{3, 1}}, {3})
			.insert_multisets({{3, 1}, {1, 1}}, {3, 4})
			.insert_multisets({{4, 1}}, {4});
		const Lookup low_hand_opening_lookup = Lookup{ranks::regular}
			.insert_multisets({{1, 1}}, {1})
			.insert_multisets({{1, 2}}, {1, 2})
			.insert_multisets({{1, 3}}, {1, 2, 3})
			.insert_multisets({{1, 4}}, {1, 2, 3, 4})
			.insert_multisets({{2, 1}}, {2})
			.insert_multisets({{2, 1}, {1, 1}}, {2, 3})
			.insert_multisets({{2, 1}, {1, 2}}, {2, 3, 4})
			.insert_multisets({{2, 2}}, {2, 3, 4})
			.insert_multisets({{3, 1}}, {3})
			.insert_multisets({{3, 1}, {1, 1}}, {3, 4})
			.insert_multisets({{4, 1}}, {4});
	}

	void State::setup(std::size_t street_index) {
		const auto& street = rules_->streets[street_index];
		auto k = street.private_deal_faces.size();

		street_index_ = street_index;
		discard_card_mask_ = 0;

		if (street_index)
			collect();

		private_deal_count_ = k * std::popcount(statuses_);
		public_deal_count_ = street.public_deal_count;

		auto c = std::popcount(deck_card_mask_ | muck_card_mask_);

		if (private_deal_count_ > static_cast<std::size_t>(c)) {
			private_deal_count_ = 0;
			public_deal_count_ += k;
		} else
			for (auto b : bits(statuses_)) {
				auto& p = players_[std::countr_zero(b)];

				p.private_deal_count = k;
			}

		drawers_ = street.draw ? statuses_ : 0;
		actors_ = 0;
		betting_ = false;
	}

	void State::update() {
		while (status_) {
			auto n = std::popcount(statuses_);
			auto s = street_index_ + 1;

			if (private_deal_count_) {
				if (!rules_->automate)
					break;

				deal_private_card(*dealee(), pop_card());
			} else if (public_deal_count_) {
				if (!rules_->automate)
					break;

				deal_public_card(pop_card());
			} else if (drawers_)
				break;
			else if (!betting_)
				begin_betting();
			else if (actors_ && n > 1)
				break;
			else if (n < 2 || s == rules_->streets.size())
				teardown();
			else
				setup(s);
		}
	}

	void State::teardown() {
		const auto& r = *rules_;
		auto n = player_count();
		std::array<Chip, max_player_count> cs;
		Chip dead{};

		status_ = false;
		drawers_ = actors_ = acted_ = 0;
		betting_ = bring_in_status_ = completion_status_ = false;

		collect();

		for (auto i = 0U; i < n; ++i) {
			auto a = posted_ante(i);

			dead += a;
			cs[i] = r.starting_stacks[i] - a - players_[i].stack;
		}

		struct Pot {
			Chip amount;
			Players players;
		};

		std::array<Pot, max_player_count> pots;
		std::size_t pot_count{};
		std::array<Chip, max_player_count> ls;
		auto lb = ls.begin();
		auto le = std::copy_n(cs.begin(), n, lb);

		std::sort(lb, le);
		le = std::unique(lb, le);

		std::array<Players, max_player_count> gs;

		for (auto it = lb; it != le; ++it) {
			Players g{};

			for (auto i = 0U; i < n; ++i)
				g |= Players{cs[i] >= *it} << i;

			gs[it - lb] = g;
		}

		auto make_pots = [&](Players players) {
			Chip previous{};
			auto amount = dead;
			Players last{};

			pot_count = 0;

			for (auto it = lb; it != le; ++it) {
				auto g = gs[it - lb];
				auto ps = g & players;

				amount += std::popcount(g) * (*it - previous);

				if (pot_count && ps == last)
					pots[pot_count - 1].amount += amount;
				else if (amount) {
					pots[pot_count++] = {amount, ps};
					last = ps;
				}

				amount = 0;
				previous = *it;
			}
		};
		auto player = [&](Players b) -> Player& {
			return players_[std::countr_zero(b)];
		};

		if (std::has_single_bit(statuses_)) {
			auto& p = player(statuses_);

			make_pots(statuses_);

			for (auto j = 0U; j < pot_count; ++j)
				if (pots[j].players)
					p.stack += pots[j].amount;

			return;
		}

		auto e = r.evaluators.size();
		auto l = static_cast<std::size_t>(std::popcount(statuses_));
		std::array<Hand, 16> hb;
		std::vector<Hand> hv;

		if (l * e > hb.size())
			hv.resize(l * e);

		auto hs = hv.empty() ? hb.data() : hv.data();
		auto hand = [&](Players b, std::size_t k) -> Hand& {
			return hs[std::popcount(statuses_ & (b - 1)) * e + k];
		};

		for (auto b : bits(statuses_))
			for (auto k = 0U; k < e; ++k)
				hand(b, k) = r.evaluators[k](
					player(b).private_card_mask,
					public_card_mask_
				);

		auto split = [&](const Pot& pot, auto push) {
			auto qualifies = [&](std::size_t k) {
				for (auto b : bits(pot.players))
					if (hand(b, k))
						return true;

				return false;
			};
			std::size_t tc{};

			for (auto k = 0U; k < e; ++k)
				tc += qualifies(k);

			auto d = tc ? tc : e;
			auto first = true;

			for (auto k = 0U; k < e; ++k) {
				if (tc && !qualifies(k))
					continue;

				Players ws{};
				Hand best;

				for (auto b : bits(pot.players)) {
					auto h = hand(b, k);

					if (!ws || h > best) {
						best = h;
						ws = b;
					} else if (h == best)
						ws |= b;
				}

				auto share = pot.amount / d;

				if (first)
					share += pot.amount % d;

				push(share, ws, k);
				first = false;
			}
		};

		Players winners{};

		make_pots(statuses_);

		for (auto j = 0U; j < pot_count; ++j)
			split(pots[j], [&](Chip, Players ws, std::size_t) {
				winners |= ws;
			});

		auto position = std::ranges::any_of(
			r.streets,
			[](const Street& s) {
				return s.open == Open::position;
			}
		);
		auto ordered = [&](Mask card_mask) {
			std::vector<std::pair<std::uint16_t, Mask>> ocms;
			std::vector<Mask> cms;

			for (auto b : bits(card_mask)) {
				auto o = deal_orders_[std::countr_zero(b)];

				ocms.emplace_back(o, b);
			}

			std::ranges::sort(ocms);

			for (auto [_, cm] : ocms)
				cms.push_back(cm);

			return cms;
		};
		auto key = [&](Players b, std::size_t k) {
			const auto& ev = r.evaluators[k];
			const auto& rs = ev.lookup.ranks;
			Mask m{};
			Mask km{};

			if (hand(b, k))
				m = combination(
					ev,
					ordered(player(b).private_card_mask),
					ordered(public_card_mask_),
					*hand(b, k)
				);

			for (auto c : bits(m)) {
				auto o = std::countr_zero(c);
				auto q = to_rank(o / suit_count);
				auto i = std::ranges::find(rs, q) - rs.begin();

				km |= 1ULL << (i * suit_count + o % suit_count);
			}

			return km;
		};
		auto odd = [&](Players ws, std::size_t k) {
			auto o = ws & -ws;

			if (!position) {
				auto best = key(o, k);

				for (auto b : bits(ws & ~o))
					if (auto c = key(b, k); c > best) {
						best = c;
						o = b;
					}
			}

			return o;
		};
		std::array<Chip, max_player_count> amounts;
		Players previous{};
		Chip total{};
		auto push = [&](Chip share, Players ws, std::size_t k) {
			auto wc = static_cast<Chip>(std::popcount(ws));

			if (!share || !wc)
				return;

			auto o = wc > 1 ? odd(ws, k) : ws;
			auto amount = [&](Chip c, Players b) {
				return c / wc + (b == o ? c % wc : 0);
			};
			auto same = ws == previous;
			auto even = same;

			total = (same ? total : 0) + share;

			if (same)
				for (auto b : bits(ws)) {
					auto c = amount(total, b);

					if (c < amounts[std::countr_zero(b)])
						even = false;
				}

			for (auto b : bits(ws)) {
				auto& a = amounts[std::countr_zero(b)];
				auto c = amount(share, b);

				if (even)
					c = amount(total, b) - a;

				player(b).stack += c;
				a = (same ? a : 0) + c;
			}

			previous = ws;
		};

		make_pots(winners);

		for (auto j = 0U; j < pot_count; ++j) {
			previous = 0;
			split(pots[j], push);
		}
	}

	void State::collect() {
		Chip first{};
		Chip second{};
		std::size_t j{};

		for (auto i = 0U; i < players_.size(); ++i) {
			auto b = players_[i].bet;

			if (b > first) {
				second = first;
				first = b;
				j = i;
			} else if (b > second)
				second = b;
		}

		players_[j].stack += first - second;

		for (auto& p : players_)
			p.bet = 0;

		max_bet_ = 0;
	}

	void State::log(
			Action action,
			std::size_t player_index,
			Mask card_mask,
			Chip amount
	) {
		if (rules_->record)
			operations_.push_back({
				action,
				street_index_,
				player_index,
				card_mask,
				amount,
			});
	}

	Chip State::posted_ante(std::size_t player_index) const {
		const auto& r = *rules_;
		auto i = player_index;
		auto j = player_count() == 2 ? 1 - i : i;

		return std::min(r.antes[j], r.starting_stacks[i]);
	}

	void State::begin_betting() {
		const auto& r = *rules_;
		Chip first{};
		Chip second{};

		for (auto b : bits(statuses_)) {
			const auto& p = players_[std::countr_zero(b)];
			auto t = p.stack + p.bet;

			second = std::max(second, std::min(first, t));
			first = std::max(first, t);
		}

		actors_ = 0;

		for (auto b : bits(statuses_)) {
			const auto& p = players_[std::countr_zero(b)];

			if (p.stack && second > p.bet)
				actors_ |= b;
		}

		cursor_ = opener();
		acted_ = 0;
		bet_raise_count_ = max_bet_ != 0;
		max_bet_raise_ = 0;
		short_all_in_sum_ = 0;
		bring_in_status_ = !street_index_ && r.bring_in;
		completion_status_ = bring_in_status_;
		betting_ = true;

		if (
			std::has_single_bit(actors_)
			&& players_[std::countr_zero(actors_)].bet >= max_bet_
		)
			actors_ = 0;
	}

	std::size_t State::opener() const {
		auto n = player_count();
		std::size_t o{};

		switch (rules_->streets[street_index_].open) {
		case Open::position: {
			Chip b{};

			for (auto i = 0U; i < n; ++i)
				if (players_[i].bet >= b) {
					b = players_[i].bet;
					o = i;
				}

			o = o + 1 < n ? o + 1 : 0;

			break;
		}
		case Open::low_card: {
			auto best = 64;

			for (auto i = 0U; i < n; ++i) {
				auto m = players_[i].up_card_mask;

				if (!(statuses_ & bit(i)) || !m)
					continue;

				m = ace_high(m);

				if (std::countr_zero(m) < best) {
					best = std::countr_zero(m);
					o = i;
				}
			}

			break;
		}
		case Open::high_card: {
			auto best = -1;

			for (auto i = 0U; i < n; ++i) {
				auto m = players_[i].up_card_mask;

				if (!(statuses_ & bit(i)) || !m)
					continue;

				if (63 - std::countl_zero(m) > best) {
					best = 63 - std::countl_zero(m);
					o = i;
				}
			}

			break;
		}
		case Open::low_hand:
		case Open::high_hand:
		case Open::high_hand_then_high_card: {
			auto open = rules_->streets[street_index_].open;
			auto low = open == Open::low_hand;
			auto tie = open == Open::high_hand_then_high_card;
			const auto& l = low
				? low_hand_opening_lookup
				: high_hand_opening_lookup;
			std::optional<Value> best;
			Mask top{};

			for (auto i = 0U; i < n; ++i) {
				auto m = players_[i].up_card_mask;

				if (!(statuses_ & bit(i)) || !l.test(m))
					continue;

				auto v = l.query(m);
				auto h = ace_high(m);

				if (
					!best
					|| (low ? v < *best : v > *best)
					|| (tie && v == *best && h > top)
				) {
					best = v;
					top = h;
					o = i;
				}
			}

			break;
		}
		}

		return o;
	}

	std::size_t State::pop_actor() {
		auto i = next(actors_, cursor_);

		actors_ &= ~bit(i);
		acted_ |= bit(i);
		cursor_ = i + 1 < player_count() ? i + 1 : 0;

		return i;
	}

	Chip State::call_to() const {
		const auto& r = *rules_;
		auto a = max_bet_;

		if (completion_status_)
			a = std::max(a, r.bring_in);

		if (r.full_blind_straddle && !street_index_)
			a = std::max(a, std::ranges::max(r.blind_straddles));

		return a;
	}

	bool State::open_pair() const {
		for (auto b : bits(statuses_))
			if (paired(players_[std::countr_zero(b)].up_card_mask))
				return true;

		return false;
	}

	std::pair<Chip, Chip> State::raise_to_range() const {
		const auto& r = *rules_;
		const auto& p = players_[next(actors_, cursor_)];
		auto all_in = p.stack + p.bet;
		auto t = call_to();
		auto min = std::max(
			max_bet_raise_,
			r.streets[street_index_].min_bet_raise
		);

		if (!completion_status_)
			min += t;

		min = std::min(min, all_in);

		auto max = all_in;

		if (r.limit == Limit::fixed) {
			max = min;

			if (r.open_pair_big_bet && open_pair()) {
				Chip b{};

				for (const auto& s : r.streets)
					b = std::max(b, s.min_bet_raise);

				max = std::max(min, std::min(all_in, t + b));
			}
		} else if (r.limit == Limit::pot && !r.pot_limit_overbet)
			max = std::min(
				all_in,
				std::max(min, 2 * t - p.bet + pot())
			);

		return {min, max};
	}

	Mask State::pop_card() {
		const auto& d = rules_->deck;

		if (!deck_card_mask_) {
			deck_card_mask_ = muck_card_mask_ & ~discard_card_mask_;

			if (!deck_card_mask_)
				deck_card_mask_ = muck_card_mask_;

			muck_card_mask_ &= ~deck_card_mask_;
			discard_card_mask_ &= muck_card_mask_;
			deck_index_ = 0;
		}

		if (!deck_card_mask_)
			throw Transgression{"no cards left"};

		while (!(d[deck_index_] & deck_card_mask_))
			++deck_index_;

		return d[deck_index_++];
	}

	void State::deal_private_card(
			std::size_t player_index,
			Mask card_mask
	) {
		const auto& street = rules_->streets[street_index_];
		const auto& fs = street.private_deal_faces;
		auto& p = players_[player_index];
		auto f = Face::down;

		if (!fs.empty())
			f = fs[fs.size() - p.private_deal_count];

		if (f == Face::up)
			p.up_card_mask |= card_mask;

		p.private_card_mask |= card_mask;
		--p.private_deal_count;
		--private_deal_count_;
		deck_card_mask_ &= ~card_mask;
		muck_card_mask_ &= ~card_mask;
		discard_card_mask_ &= ~card_mask;
		deal_orders_[std::countr_zero(card_mask)] = deal_order_++;
		log(Action::private_deal, player_index, card_mask, 0);
	}

	void State::deal_public_card(Mask card_mask) {
		public_card_mask_ |= card_mask;
		--public_deal_count_;
		deck_card_mask_ &= ~card_mask;
		muck_card_mask_ &= ~card_mask;
		discard_card_mask_ &= ~card_mask;
		deal_orders_[std::countr_zero(card_mask)] = deal_order_++;
		log(Action::public_deal, 0, card_mask, 0);
	}

	const char* State::check_transition() const {
		return status_ ? nullptr : "terminal state";
	}

	const char* State::check_event() const {
		return check_transition();
	}

	const char* State::check_deal() const {
		return check_event();
	}

	const char* State::check_action() const {
		if (auto e = check_transition())
			return e;
		else if (private_deal_count_)
			return "pending private card dealing";
		else if (public_deal_count_)
			return "pending public card dealing";

		return nullptr;
	}

	const char* State::check_betting_action() const {
		if (auto e = check_action())
			return e;
		else if (drawers_)
			return "pending draws";
		else if (!actors_)
			return "no actors";

		return nullptr;
	}

	const char* State::check_cards(
			const std::vector<Mask>& card_masks,
			Mask card_mask
	) const {
		Mask m{};

		for (auto cm : card_masks) {
			if (!std::has_single_bit(cm))
				return "not a card";
			else if (m & cm)
				return "duplicate cards";

			m |= cm;
		}

		return m & ~card_mask ? "unavailable cards" : nullptr;
	}

	const char* State::check_private_deal(
			const std::vector<Mask>& card_masks
	) const {
		if (auto e = check_deal())
			return e;
		else if (!private_deal_count_)
			return "no pending private card dealing";
		auto m = deck_card_mask_ | muck_card_mask_;

		if (card_masks.size() > players_[*dealee()].private_deal_count)
			return "too many cards";
		else if (!m)
			return "no cards left";

		return check_cards(card_masks, m);
	}

	const char* State::check_public_deal(
			const std::vector<Mask>& card_masks
	) const {
		auto m = deck_card_mask_ | muck_card_mask_;

		if (auto e = check_deal())
			return e;
		else if (private_deal_count_)
			return "pending private card dealing";
		else if (!public_deal_count_)
			return "no pending public card dealing";
		else if (card_masks.size() > public_deal_count_)
			return "too many cards";
		else if (
			static_cast<std::size_t>(std::popcount(m))
			< (card_masks.empty() ? public_deal_count_ : 0)
		)
			return "not enough cards left";

		return check_cards(card_masks, m);
	}

	const char* State::check_draw(
			const std::vector<Mask>& card_masks
	) const {
		if (auto e = check_action())
			return e;
		else if (!drawers_)
			return "no pending draws";

		return check_cards(
			card_masks,
			players_[std::countr_zero(drawers_)].private_card_mask
		);
	}

	const char* State::check_fold() const {
		if (auto e = check_betting_action())
			return e;
		else if (bring_in_status_)
			return "pending bring-in or completion";

		return nullptr;
	}

	const char* State::check_call() const {
		if (auto e = check_betting_action())
			return e;
		else if (bring_in_status_)
			return "pending bring-in or completion";

		return nullptr;
	}

	const char* State::check_bring_in() const {
		if (auto e = check_betting_action())
			return e;
		else if (!bring_in_status_)
			return "no pending bring-in";

		return nullptr;
	}

	const char* State::check_raise() const {
		if (auto e = check_betting_action())
			return e;

		const auto& street = rules_->streets[street_index_];
		auto i = next(actors_, cursor_);
		const auto& p = players_[i];
		auto t = call_to();
		auto call = std::min(p.stack, t - p.bet);
		Chip c = rules_->limit == Limit::fixed ? 2 : 1;

		if (!bring_in_status_ && c * call < max_bet_raise_)
			return "facing an incomplete all-in";
		else if (
			street.max_bet_raise_count
			&& bet_raise_count_ >= *street.max_bet_raise_count
		)
			return "no more completions, bets, or raises";
		else if (
			short_all_in_sum_
			&& acted_ & bit(i)
			&& c * short_all_in_sum_ < max_bet_raise_
		)
			return "already acted and facing incomplete all-ins";
		else if (p.stack <= t - p.bet)
			return "covered";

		for (auto b : bits(statuses_ & ~bit(i))) {
			const auto& q = players_[std::countr_zero(b)];

			if (q.stack + q.bet > t)
				return nullptr;
		}

		return "nobody to call";
	}

	const char* State::check_raise_to(
			std::optional<Chip> amount,
			Chip& raise_to
	) const {
		if (auto e = check_raise())
			return e;

		auto [min, max] = raise_to_range();

		raise_to = amount.value_or(min);

		if (raise_to < min)
			return "below the minimum";
		else if (raise_to > max)
			return "above the maximum";
		else if (
			rules_->limit == Limit::fixed
			&& raise_to != min
			&& raise_to != max
		)
			return "neither the minimum nor the maximum";

		return nullptr;
	}

	State::State(
			Limit limit,
			std::vector<Street> streets,
			std::vector<Mask> deck,
			std::vector<Evaluator> evaluators,
			std::vector<Chip> antes,
			std::vector<Chip> blind_straddles,
			Chip bring_in,
			std::vector<Chip> starting_stacks,
			bool automate,
			bool open_pair_big_bet,
			bool full_blind_straddle,
			bool pot_limit_overbet,
			bool record
	) {
		auto n = starting_stacks.size();

		if (n < 2)
			throw std::invalid_argument{"fewer than 2 players"};
		else if (n > max_player_count)
			throw std::invalid_argument{"more than 64 players"};
		else if (streets.empty())
			throw std::invalid_argument{"no streets"};
		else if (streets.front().private_deal_faces.empty())
			throw std::invalid_argument{"no private deal first"};
		else if (evaluators.empty())
			throw std::invalid_argument{"no evaluators"};
		else if (antes.size() > n || blind_straddles.size() > n)
			throw std::invalid_argument{"too many antes or blinds"};
		else if (std::ranges::contains(starting_stacks, 0))
			throw std::invalid_argument{"empty starting stack"};
		else if (
			bring_in
			&& std::ranges::any_of(blind_straddles, std::identity{})
		)
			throw std::invalid_argument{"both bring-in and blinds"};

		for (const auto& s : streets) {
			auto d = !s.private_deal_faces.empty();

			if (!d && !s.public_deal_count && !s.draw)
				throw std::invalid_argument{"no deal or draw"};
			else if (d && s.draw)
				throw std::invalid_argument{"deal and draw"};
			else if (!s.min_bet_raise)
				throw std::invalid_argument{"no min bet/raise"};
		}

		if (bring_in >= streets.front().min_bet_raise)
			throw std::invalid_argument{"bring-in not below bet"};

		for (auto cm : deck)
			if (!std::has_single_bit(cm) || deck_card_mask_ & cm)
				throw std::invalid_argument{"invalid deck"};
			else
				deck_card_mask_ |= cm;

		antes.resize(n);
		blind_straddles.resize(n);

		auto cc = std::ranges::fold_left(
			starting_stacks,
			Chip{},
			std::plus{}
		);

		rules_ = std::make_shared<const Rules>(Rules{
			limit,
			std::move(streets),
			std::move(deck),
			std::move(evaluators),
			std::move(antes),
			std::move(blind_straddles),
			bring_in,
			std::move(starting_stacks),
			automate,
			open_pair_big_bet,
			full_blind_straddle,
			pot_limit_overbet,
			record,
			cc,
		});
		players_.resize(n);

		const auto& r = *rules_;

		for (auto i = 0U; i < n; ++i) {
			auto& p = players_[i];
			auto s = r.starting_stacks[i];
			auto ante = posted_ante(i);
			auto blind = std::min(
				r.blind_straddles[n == 2 ? 1 - i : i],
				s - ante
			);

			p.stack = s - ante - blind;
			p.bet = blind;
			max_bet_ = std::max(max_bet_, blind);
		}

		statuses_ = n == max_player_count ? ~Players{} : bit(n) - 1;

		setup(0);
		update();
	}

	Limit State::limit() const {
		return rules_->limit;
	}

	const std::vector<Street>& State::streets() const {
		return rules_->streets;
	}

	const std::vector<Mask>& State::deck() const {
		return rules_->deck;
	}

	const std::vector<Evaluator>& State::evaluators() const {
		return rules_->evaluators;
	}

	const std::vector<Chip>& State::antes() const {
		return rules_->antes;
	}

	const std::vector<Chip>& State::blind_straddles() const {
		return rules_->blind_straddles;
	}

	Chip State::bring_in() const {
		return rules_->bring_in;
	}

	const std::vector<Chip>& State::starting_stacks() const {
		return rules_->starting_stacks;
	}

	bool State::automate() const {
		return rules_->automate;
	}

	bool State::open_pair_big_bet() const {
		return rules_->open_pair_big_bet;
	}

	bool State::full_blind_straddle() const {
		return rules_->full_blind_straddle;
	}

	bool State::pot_limit_overbet() const {
		return rules_->pot_limit_overbet;
	}

	bool State::record() const {
		return rules_->record;
	}

	std::size_t State::player_count() const {
		return players_.size();
	}

	bool State::status() const {
		return status_;
	}

	std::optional<std::size_t> State::street_index() const {
		std::optional<std::size_t> s;

		if (status_)
			s = street_index_;

		return s;
	}

	bool State::status(std::size_t player_index) const {
		if (player_index >= player_count())
			throw std::out_of_range{"player index"};

		return statuses_ & bit(player_index);
	}

	Chip State::stack(std::size_t player_index) const {
		return players_.at(player_index).stack;
	}

	Chip State::bet(std::size_t player_index) const {
		return players_.at(player_index).bet;
	}

	Payoff State::payoff(std::size_t player_index) const {
		auto s = rules_->starting_stacks.at(player_index);

		return static_cast<Payoff>(stack(player_index))
			- static_cast<Payoff>(s);
	}

	Mask State::private_card_mask(std::size_t player_index) const {
		return players_.at(player_index).private_card_mask;
	}

	Mask State::up_card_mask(std::size_t player_index) const {
		return players_.at(player_index).up_card_mask;
	}

	Mask State::public_card_mask() const {
		return public_card_mask_;
	}

	Mask State::deck_card_mask() const {
		return deck_card_mask_;
	}

	Mask State::muck_card_mask() const {
		return muck_card_mask_;
	}

	Chip State::pot() const {
		if (!status_)
			return 0;

		auto c = rules_->chip_count;

		for (const auto& p : players_)
			c -= p.stack;

		return c;
	}

	Hand State::hand(
			std::size_t player_index,
			std::size_t evaluator_index
	) const {
		Hand h;

		if (status(player_index))
			h = rules_->evaluators.at(evaluator_index)(
				players_[player_index].private_card_mask,
				public_card_mask_
			);

		return h;
	}

	std::vector<bool> State::statuses() const {
		std::vector<bool> ss(player_count());

		for (auto i = 0U; i < ss.size(); ++i)
			ss[i] = statuses_ & bit(i);

		return ss;
	}

	std::vector<Chip> State::stacks() const {
		std::vector<Chip> ss(player_count());

		for (auto i = 0U; i < ss.size(); ++i)
			ss[i] = players_[i].stack;

		return ss;
	}

	std::vector<Chip> State::bets() const {
		std::vector<Chip> bs(player_count());

		for (auto i = 0U; i < bs.size(); ++i)
			bs[i] = players_[i].bet;

		return bs;
	}

	std::vector<Payoff> State::payoffs() const {
		std::vector<Payoff> ps(player_count());

		for (auto i = 0U; i < ps.size(); ++i)
			ps[i] = payoff(i);

		return ps;
	}

	const std::vector<Operation>& State::operations() const {
		return operations_;
	}

	std::optional<std::size_t> State::dealee() const {
		std::optional<std::size_t> d;
		std::size_t c{};

		if (private_deal_count_)
			for (auto i = 0U; i < players_.size(); ++i)
				if (players_[i].private_deal_count > c) {
					c = players_[i].private_deal_count;
					d = i;
				}

		return d;
	}

	std::size_t State::public_deal_count() const {
		return public_deal_count_;
	}

	std::optional<std::size_t> State::actor() const {
		std::optional<std::size_t> a;

		if (!check_action()) {
			if (drawers_)
				a = std::countr_zero(drawers_);
			else if (actors_)
				a = next(actors_, cursor_);
		}

		return a;
	}

	std::optional<Chip> State::call_amount() const {
		std::optional<Chip> a;

		if (!check_call()) {
			const auto& p = players_[next(actors_, cursor_)];

			a = std::min(p.stack, call_to() - p.bet);
		}

		return a;
	}

	std::optional<Chip> State::bring_in_amount() const {
		std::optional<Chip> a;

		if (!check_bring_in())
			a = std::min(
				players_[next(actors_, cursor_)].stack,
				rules_->bring_in
			);

		return a;
	}

	std::optional<Chip> State::min_raise_to() const {
		std::optional<Chip> a;

		if (!check_raise())
			a = raise_to_range().first;

		return a;
	}

	std::optional<Chip> State::max_raise_to() const {
		std::optional<Chip> a;

		if (!check_raise())
			a = raise_to_range().second;

		return a;
	}

	void State::verify_private_deal(
			const std::vector<Mask>& card_masks
	) const {
		if (auto e = check_private_deal(card_masks))
			throw Transgression{e};
	}

	bool State::query_private_deal(
			const std::vector<Mask>& card_masks
	) const {
		return !check_private_deal(card_masks);
	}

	void State::apply_private_deal(const std::vector<Mask>& card_masks) {
		verify_private_deal(card_masks);

		auto i = *dealee();

		if (card_masks.empty())
			deal_private_card(i, pop_card());
		else
			for (auto cm : card_masks)
				deal_private_card(i, cm);

		update();
	}

	void State::verify_public_deal(
			const std::vector<Mask>& card_masks
	) const {
		if (auto e = check_public_deal(card_masks))
			throw Transgression{e};
	}

	bool State::query_public_deal(
			const std::vector<Mask>& card_masks
	) const {
		return !check_public_deal(card_masks);
	}

	void State::apply_public_deal(const std::vector<Mask>& card_masks) {
		verify_public_deal(card_masks);

		if (card_masks.empty())
			while (public_deal_count_)
				deal_public_card(pop_card());
		else
			for (auto cm : card_masks)
				deal_public_card(cm);

		update();
	}

	void State::verify_draw(const std::vector<Mask>& card_masks) const {
		if (auto e = check_draw(card_masks))
			throw Transgression{e};
	}

	bool State::query_draw(const std::vector<Mask>& card_masks) const {
		return !check_draw(card_masks);
	}

	void State::apply_draw(const std::vector<Mask>& card_masks) {
		verify_draw(card_masks);

		auto i = std::countr_zero(drawers_);
		auto& p = players_[i];

		drawers_ &= ~bit(i);

		for (auto cm : card_masks) {
			p.private_card_mask &= ~cm;
			p.up_card_mask &= ~cm;
			muck_card_mask_ |= cm;
			discard_card_mask_ |= cm;
		}

		p.private_deal_count += card_masks.size();
		private_deal_count_ += card_masks.size();
		log(Action::draw, i, mask_bits(card_masks), 0);
		update();
	}

	void State::verify_fold() const {
		if (auto e = check_fold())
			throw Transgression{e};
	}

	bool State::query_fold() const {
		return !check_fold();
	}

	void State::apply_fold() {
		verify_fold();

		auto i = pop_actor();
		auto& p = players_[i];

		statuses_ &= ~bit(i);
		muck_card_mask_ |= p.private_card_mask;
		p.private_card_mask = p.up_card_mask = 0;
		log(Action::fold, i, 0, 0);
		update();
	}

	void State::verify_call() const {
		if (auto e = check_call())
			throw Transgression{e};
	}

	bool State::query_call() const {
		return !check_call();
	}

	void State::apply_call() {
		verify_call();

		auto i = pop_actor();
		auto& p = players_[i];
		auto a = std::min(p.stack, call_to() - p.bet);

		p.stack -= a;
		p.bet += a;
		max_bet_ = std::max(max_bet_, p.bet);
		log(Action::call, i, 0, a);
		update();
	}

	void State::verify_bring_in() const {
		if (auto e = check_bring_in())
			throw Transgression{e};
	}

	bool State::query_bring_in() const {
		return !check_bring_in();
	}

	void State::apply_bring_in() {
		verify_bring_in();

		auto i = pop_actor();
		auto& p = players_[i];
		auto a = std::min(p.stack, rules_->bring_in);

		p.stack -= a;
		p.bet += a;
		max_bet_ = std::max(max_bet_, p.bet);
		bring_in_status_ = false;
		log(Action::bring_in, i, 0, a);
		update();
	}

	Chip State::verify_raise_to(std::optional<Chip> amount) const {
		Chip a{};

		if (auto e = check_raise_to(amount, a))
			throw Transgression{e};

		return a;
	}

	bool State::query_raise_to(std::optional<Chip> amount) const {
		Chip a{};

		return !check_raise_to(amount, a);
	}

	void State::apply_raise_to(std::optional<Chip> amount) {
		auto a = verify_raise_to(amount);
		auto i = pop_actor();
		auto& p = players_[i];
		auto r = a - call_to();

		p.stack -= a - p.bet;
		p.bet = a;
		max_bet_ = a;
		bring_in_status_ = completion_status_ = false;
		actors_ = 0;

		for (auto b : bits(statuses_ & ~bit(i)))
			if (players_[std::countr_zero(b)].stack)
				actors_ |= b;

		if (r >= max_bet_raise_)
			acted_ = bit(i);

		max_bet_raise_ = std::max(max_bet_raise_, r);
		++bet_raise_count_;

		if (p.stack)
			short_all_in_sum_ = 0;
		else
			short_all_in_sum_ += r;

		if (short_all_in_sum_ >= max_bet_raise_)
			short_all_in_sum_ = 0;

		log(Action::raise_to, i, 0, a);
		update();
	}
}
