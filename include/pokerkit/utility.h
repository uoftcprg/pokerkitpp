#ifndef POKERKIT_UTILITY_H
#define POKERKIT_UTILITY_H

#include <immintrin.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdlib>
#include <generator>
#include <iterator>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace pokerkit {
	template<typename Begin, typename End, typename Out>
	std::generator<std::monostate> combinations(
			Begin begin,
			End end,
			Out out,
			std::size_t k
	) {
		if (!k)
			co_yield {};
		else if (begin != end) {
			*out = *begin;
			begin = std::next(begin);

			co_yield std::ranges::elements_of(
				combinations(
					begin,
					end,
					std::next(out),
					k - 1
				)
			);
			co_yield std::ranges::elements_of(
				combinations(begin, end, out, k)
			);
		}
	}

	template<typename In, typename Out>
	std::generator<std::monostate> combinations(
			const In& in,
			Out out,
			std::size_t k
	) {
		co_yield std::ranges::elements_of(
			combinations(
				std::ranges::begin(in),
				std::ranges::end(in),
				out,
				k
			)
		);
	}

	template<typename In>
	std::generator<In> combinations(const In& in, std::size_t k) {
		auto o = in;
		auto b = std::ranges::begin(o);
		auto e = std::next(b, k);

		for (auto _ : combinations(in, b, k))
			co_yield {b, e};
	}

	using Hash = unsigned long long;

	constexpr Hash FNV_offset_basis = 14695981039346656037ULL;
	constexpr Hash FNV_prime = 1099511628211ULL;

	constexpr Hash FNV_1a(const std::string& data) {
		auto h = FNV_offset_basis;

		for (auto b : data) {
			h ^= b;
			h *= FNV_prime;
		}

		return h;
	}

	using Mask = unsigned long long;

	struct Bits {
		struct Iterator {
			using value_type = Mask;
			using difference_type = std::ptrdiff_t;

			Mask mask;

			constexpr Mask operator*() const {
				return mask & -mask;
			}

			constexpr Iterator& operator++() {
				mask -= **this;

				return *this;
			}

			constexpr void operator++(int) {
				++*this;
			}

			constexpr bool operator==(Iterator that) const {
			       	return mask == that.mask;
			}
		};

		const Mask mask;

		constexpr Iterator begin() const {
			return {mask};
		}

		constexpr Iterator end() const {
			return {};
		}
	};

	constexpr Bits bits(Mask mask) {
		return Bits{mask};
	}

	struct Submasks {
		struct Iterator {
			using value_type = Mask;
			using difference_type = std::ptrdiff_t;

			Mask i;
			Mask j;
			Mask mask;

			constexpr Mask operator*() const {
				return _pdep_u64(i, mask);
			}

			constexpr Iterator& operator++() {
				auto u = i & -i;
				auto v = i + u;

				i = (((v ^ i) >> 2) / u) | v;

				return *this;
			}

			constexpr void operator++(int) {
				++*this;
			}

			constexpr bool operator==(std::default_sentinel_t)
					const {
			       	return i >= j;
			}
		};

		const Mask mask;
		const std::size_t k;

		constexpr Iterator begin() const {
			auto i = (1ULL << k) - 1;
			auto j = 1ULL << std::popcount(mask);

			return {i, j, mask};
		}

		constexpr std::default_sentinel_t end() const {
			return std::default_sentinel;
		}
	};

	constexpr Submasks submasks(Mask mask, std::size_t k) {
		return Submasks{mask, k};
	}

	constexpr Mask mask_bits(std::ranges::range auto&& masks) {
		Mask m{};

		for (auto v : masks)
			m |= v;

		return m;
	}

	using Ordinal = std::size_t;

	enum class Suit {club, diamond, heart, spade};

	constexpr std::size_t suit_count{4};
	constexpr std::array<Suit, suit_count> suits{
		Suit::club,
		Suit::diamond,
		Suit::heart,
		Suit::spade,
	};
	constexpr std::string raw_suits{"cdhs"};
	constexpr Mask suit_mask = 0b1111ULL;

	constexpr Ordinal ordinal(Suit suit) {
		return std::to_underlying(suit);
	}

	constexpr Mask mask(Suit suit) {
		return 1ULL << ordinal(suit);
	}

	constexpr Suit to_suit(Ordinal ordinal) {
		return static_cast<Suit>(ordinal);
	}

	constexpr Suit to_suit(char raw_suit) {
		return to_suit(raw_suits.find(raw_suit));
	}

	constexpr char to_char(Suit suit) {
		return raw_suits[ordinal(suit)];
	}

	enum class Rank {
		ace,
		deuce,
		trey,
		four,
		five,
		six,
		seven,
		eight,
		nine,
		ten,
		jack,
		queen,
		king,
	};

	constexpr std::size_t rank_count{13};
	constexpr std::string raw_ranks{"A23456789TJQK"};
	constexpr Mask rank_mask = 0x1111111111111ULL;

	constexpr Ordinal ordinal(Rank rank) {
		return std::to_underlying(rank);
	}

	constexpr Mask mask(Rank rank) {
		return 1ULL << ordinal(rank) * suit_count;
	}

	constexpr Rank to_rank(Ordinal ordinal) {
		return static_cast<Rank>(ordinal);
	}

	constexpr Rank to_rank(char raw_rank) {
		return to_rank(raw_ranks.find(raw_rank));
	}

	constexpr char to_char(Rank rank) {
		return raw_ranks[ordinal(rank)];
	}

	namespace ranks {
		constexpr std::array<Rank, 13> standard{
			Rank::deuce,
			Rank::trey,
			Rank::four,
			Rank::five,
			Rank::six,
			Rank::seven,
			Rank::eight,
			Rank::nine,
			Rank::ten,
			Rank::jack,
			Rank::queen,
			Rank::king,
			Rank::ace,
		};
		constexpr std::array<Rank, 9> short_deck_holdem{
			Rank::six,
			Rank::seven,
			Rank::eight,
			Rank::nine,
			Rank::ten,
			Rank::jack,
			Rank::queen,
			Rank::king,
			Rank::ace,
		};
		constexpr std::array<Rank, 13> regular{
			Rank::ace,
			Rank::deuce,
			Rank::trey,
			Rank::four,
			Rank::five,
			Rank::six,
			Rank::seven,
			Rank::eight,
			Rank::nine,
			Rank::ten,
			Rank::jack,
			Rank::queen,
			Rank::king,
		};
		constexpr std::array<Rank, 8> eight_or_better_low{
			Rank::ace,
			Rank::deuce,
			Rank::trey,
			Rank::four,
			Rank::five,
			Rank::six,
			Rank::seven,
			Rank::eight,
		};
		constexpr std::array<Rank, 3> kuhn_poker{
			Rank::jack,
			Rank::queen,
			Rank::king,
		};
		constexpr std::array<Rank, 10> numeral211_holdem{
			Rank::deuce,
			Rank::trey,
			Rank::four,
			Rank::five,
			Rank::six,
			Rank::seven,
			Rank::eight,
			Rank::nine,
			Rank::ten,
			Rank::ace,
		};
		constexpr std::array<Rank, 5> royal_poker{
			Rank::ten,
			Rank::jack,
			Rank::queen,
			Rank::king,
			Rank::ace,
		};
	}

	using Card = std::pair<Rank, Suit>;

	constexpr Rank& rank(Card& card) {
		return card.first;
	}

	constexpr Suit& suit(Card& card) {
		return card.second;
	}

	constexpr const Rank& rank(const Card& card) {
		return card.first;
	}

	constexpr const Suit& suit(const Card& card) {
		return card.second;
	}

	constexpr Ordinal ordinal(Card card) {
		return ordinal(rank(card)) * suit_count + ordinal(suit(card));
	}

	constexpr Mask mask(Card card) {
		return mask(rank(card)) * mask(suit(card));
	}

	constexpr Card to_card(Rank rank, Suit suit) {
		return std::make_pair(rank, suit);
	}

	constexpr Card to_card(Ordinal ordinal) {
		auto d = std::lldiv(ordinal, suit_count);
		auto ro = static_cast<Ordinal>(d.quot);
		auto so = static_cast<Ordinal>(d.rem);

		return to_card(to_rank(ro), to_suit(so));
	}

	constexpr Card to_card(std::tuple<Rank, Suit> tuple) {
		auto [r, s] = tuple;

		return to_card(r, s);
	}

	constexpr Card to_card(char raw_rank, char raw_suit) {
		return to_card(to_rank(raw_rank), to_suit(raw_suit));
	}

	constexpr Card to_card(const std::string& raw_card) {
		return to_card(raw_card.front(), raw_card.back());
	}

	constexpr std::string to_string(Card card) {
		return {to_char(rank(card)), to_char(suit(card))};
	}

	constexpr Mask to_rank_mask(Mask card_mask) {
		Mask rm{};

		for (Ordinal o{}; o < suit_count; ++o) {
			rm |= card_mask & rank_mask;
			card_mask >>= 1;
		}

		return rm;
	}

	constexpr Mask to_suit_mask(Mask card_mask) {
		Mask sm{};

		for (Ordinal o{}; o < rank_count; ++o) {
			sm |= card_mask & suit_mask;
			card_mask >>= suit_count;
		}

		return sm;
	}

	constexpr Mask to_card_mask(const std::string& raw_cards) {
		Mask cm{};

		for (auto i = 0U; i < raw_cards.size(); i += 2)
			cm |= mask(to_card(raw_cards.substr(i, 2)));

		return cm;
	}

	constexpr bool paired(Mask card_mask) {
		auto rm = to_rank_mask(card_mask);

		return std::popcount(rm) != std::popcount(card_mask);
	}

	constexpr bool unpaired(Mask card_mask) {
		return !paired(card_mask);
	}

	constexpr bool suited(Mask card_mask) {
		return std::popcount(to_suit_mask(card_mask)) <= 1;
	}

	constexpr bool unsuited(Mask card_mask) {
		return !suited(card_mask);
	}

	constexpr bool rainbow(Mask card_mask) {
		auto sm = to_suit_mask(card_mask);

		return std::popcount(sm) == std::popcount(card_mask);
	}

	constexpr std::string to_string(Mask card_mask) {
		std::string s;

		for (auto b : bits(card_mask))
			s += to_string(to_card(std::countr_zero(b)));

		return s;
	}

	namespace deck {
		extern const std::vector<Mask> standard;
		extern const std::vector<Mask> short_deck_holdem;
		extern const std::vector<Mask> regular;
		extern const std::vector<Mask> kuhn_poker;
		extern const std::vector<Mask> leduc_holdem;
		extern const std::vector<Mask> numeral211_holdem;
		extern const std::vector<Mask> royal_poker;
	}
}

#endif
