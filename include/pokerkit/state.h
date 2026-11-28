#ifndef POKERKIT_STATE_H
#define POKERKIT_STATE_H

#include <pokerkit/hand.h>
#include <pokerkit/utility.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace pokerkit {
	using Chip = std::size_t;
	using Payoff = std::make_signed_t<Chip>;

	enum class Open {
		position,
		low_card,
		high_card,
		low_hand,
		high_hand,
		high_hand_then_high_card,
	};

	enum class Face {up, down};

	struct Street {
		const std::vector<Face> private_deal_faces;
		const std::size_t public_deal_count;
		const bool draw;
		const Open open;
		const Chip min_bet_raise;
		const std::optional<std::size_t> max_bet_raise_count;
	};

	enum class Limit {fixed, pot, no};

	struct Transgression : std::runtime_error {
		using std::runtime_error::runtime_error;
	};

	enum class Action {
		private_deal,
		public_deal,
		draw,
		fold,
		call,
		bring_in,
		raise_to,
	};

	struct Operation {
		Action action;
		std::size_t street_index;
		std::size_t player_index;
		Mask card_mask;
		Chip amount;
	};

	class State {
		using Players = std::uint64_t;

		struct Rules {
			Limit limit;
			std::vector<Street> streets;
			std::vector<Mask> deck;
			std::vector<Evaluator> evaluators;
			std::vector<Chip> antes;
			std::vector<Chip> blind_straddles;
			Chip bring_in;
			std::vector<Chip> starting_stacks;
			bool automate;
			bool open_pair_big_bet;
			bool full_blind_straddle;
			bool pot_limit_overbet;
			bool record;
			std::vector<Chip> posted_antes;
			Chip chip_count;
		};

		struct Player {
			Chip stack;
			Chip bet;
			Mask private_card_mask;
			Mask up_card_mask;
			std::size_t private_deal_count;
		};

		std::shared_ptr<const Rules> rules_;
		std::vector<Player> players_;
		Players statuses_{};
		Players drawers_{};
		Players actors_{};
		Players acted_{};
		std::size_t street_index_{};
		std::size_t cursor_{};
		std::size_t private_deal_count_{};
		std::size_t public_deal_count_{};
		std::size_t deck_index_{};
		std::size_t bet_raise_count_{};
		Mask public_card_mask_{};
		Mask deck_card_mask_{};
		Mask muck_card_mask_{};
		Mask discard_card_mask_{};
		Chip max_bet_{};
		Chip max_bet_raise_{};
		Chip short_all_in_sum_{};
		bool betting_{};
		bool bring_in_status_{};
		bool completion_status_{};
		bool status_{true};
		std::array<std::uint16_t, 64> deal_orders_{};
		std::uint16_t deal_order_{};
		std::vector<Operation> operations_;

		void setup(std::size_t street_index);
		void update();
		void teardown();
		void collect();
		void log(
			Action action,
			std::size_t player_index,
			Mask card_mask,
			Chip amount
		);

		void begin_betting();
		std::size_t opener() const;
		std::size_t pop_actor();
		Chip call_to() const;
		bool open_pair() const;
		std::pair<Chip, Chip> raise_to_range() const;
		Mask pop_card();
		void deal_private_card(
			std::size_t player_index,
			Mask card_mask
		);
		void deal_public_card(Mask card_mask);

		const char* check_transition() const;
		const char* check_event() const;
		const char* check_deal() const;
		const char* check_action() const;
		const char* check_betting_action() const;
		const char* check_cards(
			const std::vector<Mask>& card_masks,
			Mask card_mask
		) const;
		const char* check_private_deal(
			const std::vector<Mask>& card_masks
		) const;
		const char* check_public_deal(
			const std::vector<Mask>& card_masks
		) const;
		const char* check_draw(
			const std::vector<Mask>& card_masks
		) const;
		const char* check_fold() const;
		const char* check_call() const;
		const char* check_bring_in() const;
		const char* check_raise() const;
		const char* check_raise_to(
			std::optional<Chip> amount,
			Chip& raise_to
		) const;
	public:
		static constexpr std::size_t max_player_count{64};

		State(
			Limit limit,
			const std::vector<Street>& streets,
			const std::vector<Mask>& deck,
			const std::vector<Evaluator>& evaluators,
			const std::vector<Chip>& antes,
			const std::vector<Chip>& blind_straddles,
			Chip bring_in,
			const std::vector<Chip>& starting_stacks,
			bool automate,
			bool open_pair_big_bet = false,
			bool full_blind_straddle = false,
			bool pot_limit_overbet = false,
			bool record = false
		);

		Limit limit() const;
		const std::vector<Street>& streets() const;
		const std::vector<Mask>& deck() const;
		const std::vector<Evaluator>& evaluators() const;
		const std::vector<Chip>& antes() const;
		const std::vector<Chip>& blind_straddles() const;
		Chip bring_in() const;
		const std::vector<Chip>& starting_stacks() const;
		bool automate() const;
		bool open_pair_big_bet() const;
		bool full_blind_straddle() const;
		bool pot_limit_overbet() const;
		bool record() const;
		std::size_t player_count() const;

		bool status() const;
		std::optional<std::size_t> street_index() const;
		bool status(std::size_t player_index) const;
		Chip stack(std::size_t player_index) const;
		Chip bet(std::size_t player_index) const;
		Payoff payoff(std::size_t player_index) const;
		Mask private_card_mask(std::size_t player_index) const;
		Mask up_card_mask(std::size_t player_index) const;
		Mask public_card_mask() const;
		Mask deck_card_mask() const;
		Mask muck_card_mask() const;
		Chip pot() const;
		Hand hand(
			std::size_t player_index,
			std::size_t evaluator_index = 0
		) const;
		std::vector<bool> statuses() const;
		std::vector<Chip> stacks() const;
		std::vector<Chip> bets() const;
		std::vector<Payoff> payoffs() const;
		const std::vector<Operation>& operations() const;

		std::optional<std::size_t> dealee() const;
		std::size_t public_deal_count() const;
		std::optional<std::size_t> actor() const;
		std::optional<Chip> call_amount() const;
		std::optional<Chip> bring_in_amount() const;
		std::optional<Chip> min_raise_to() const;
		std::optional<Chip> max_raise_to() const;

		void verify_private_deal(
			const std::vector<Mask>& card_masks = {}
		) const;
		bool query_private_deal(
			const std::vector<Mask>& card_masks = {}
		) const;
		void apply_private_deal(
			const std::vector<Mask>& card_masks = {}
		);

		void verify_public_deal(
			const std::vector<Mask>& card_masks = {}
		) const;
		bool query_public_deal(
			const std::vector<Mask>& card_masks = {}
		) const;
		void apply_public_deal(
			const std::vector<Mask>& card_masks = {}
		);

		void verify_draw(
			const std::vector<Mask>& card_masks = {}
		) const;
		bool query_draw(const std::vector<Mask>& card_masks = {}) const;
		void apply_draw(const std::vector<Mask>& card_masks = {});

		void verify_fold() const;
		bool query_fold() const;
		void apply_fold();

		void verify_call() const;
		bool query_call() const;
		void apply_call();

		void verify_bring_in() const;
		bool query_bring_in() const;
		void apply_bring_in();

		Chip verify_raise_to(
			std::optional<Chip> amount = std::nullopt
		) const;
		bool query_raise_to(
			std::optional<Chip> amount = std::nullopt
		) const;
		void apply_raise_to(std::optional<Chip> amount = std::nullopt);
	};
}

#endif
