#ifndef POKERKIT_NOTATION_H
#define POKERKIT_NOTATION_H

#include <pokerkit/game.h>
#include <pokerkit/state.h>

#include <chrono>
#include <cstddef>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace pokerkit {
	struct HandHistory {
		std::string variant;
		bool ante_trimming_status{};
		std::optional<std::size_t> starting_board_count;
		std::optional<double> max_completion_betting_or_raising_count;
		std::optional<bool> open_pair_big_betting_status;
		std::optional<bool> full_blind_or_straddle_status;
		std::optional<bool> pot_limit_overbetting_status;
		std::vector<Chip> antes;
		std::optional<std::vector<Chip>> blinds_or_straddles;
		std::optional<Chip> bring_in;
		std::optional<Chip> small_bet;
		std::optional<Chip> big_bet;
		std::optional<Chip> min_bet;
		std::vector<Chip> starting_stacks;
		std::vector<std::string> actions;
		std::optional<std::string> author;
		std::optional<std::string> event;
		std::optional<std::string> url;
		std::optional<std::string> venue;
		std::optional<std::string> address;
		std::optional<std::string> city;
		std::optional<std::string> region;
		std::optional<std::string> postal_code;
		std::optional<std::string> country;
		std::optional<std::chrono::seconds> time;
		std::optional<std::string> time_zone;
		std::optional<std::string> time_zone_abbreviation;
		std::optional<int> day;
		std::optional<int> month;
		std::optional<int> year;
		std::optional<std::variant<long long, std::string>> hand;
		std::optional<int> level;
		std::optional<std::vector<int>> seats;
		std::optional<int> seat_count;
		std::optional<std::variant<long long, std::string>> table;
		std::optional<std::vector<std::string>> players;
		std::optional<std::vector<Chip>> finishing_stacks;
		std::optional<std::vector<Chip>> winnings;
		std::optional<std::string> currency;
		std::optional<std::string> currency_symbol;
		std::optional<double> time_limit;
		std::optional<std::vector<double>> time_banks;
		std::vector<std::pair<std::string, std::string>>
			user_defined_fields;

		static HandHistory from_game_state(
			const Poker& game,
			const State& state
		);
		static std::string dumps_all(
			const std::vector<HandHistory>& hand_histories
		);
		static void dump_all(
			const std::vector<HandHistory>& hand_histories,
			std::ostream& out
		);

		std::string dumps() const;
		void dump(std::ostream& out) const;
	};
}

#endif
