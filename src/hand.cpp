#include <pokerkit/hand.h>

#include <pokerkit/lookup.h>
#include <pokerkit/utility.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#if __has_include(<sys/mman.h>)
#include <sys/mman.h>
#endif

namespace pokerkit {
	template<typename F> static void subsets(
			const Mask* card_masks,
			std::size_t count,
			std::size_t k,
			Mask card_mask,
			F& f
	) {
		if (!k)
			f(card_mask);
		else if (k == 1)
			for (std::size_t i{}; i < count; ++i)
				f(card_mask ^ card_masks[i]);
		else if (k == 2)
			for (std::size_t i{1}; i < count; ++i) {
				auto cm = card_mask ^ card_masks[i];

				for (std::size_t j{}; j < i; ++j)
					f(cm ^ card_masks[j]);
			}
		else
			for (auto i = k - 1; i < count; ++i)
				subsets(
					card_masks,
					i,
					k - 1,
					card_mask ^ card_masks[i],
					f
				);
	}

	template<typename F> static void subsets(
			Mask card_mask,
			std::size_t k,
			F f
	) {
		Mask cms[64];
		std::size_t n{};

		for (auto cm : bits(card_mask))
			cms[n++] = cm;

		if (n < k)
			return;

		if (n - k < k)
			subsets(cms, n, n - k, card_mask, f);
		else
			subsets(cms, n, k, Mask{}, f);
	}

	static Hand best(
			const Lookup& lookup,
			bool low,
			Combination combination,
			Mask private_card_mask,
			Mask public_card_mask
	) {
		constexpr auto none = std::numeric_limits<Value>::min();
		auto best = none;
		auto update = [&](Mask card_mask) {
			if (auto v = lookup.find(card_mask))
				best = std::max(best, low ? -*v : *v);
		};
		auto m = lookup.card_mask();
		auto complete = [&](Mask card_mask) {
			subsets(
				public_card_mask & m,
				3,
				[&](Mask cm) {
					update(card_mask | cm);
				}
			);
		};
		auto cm = private_card_mask | public_card_mask;

		switch (combination) {
		case Combination::standard:
			subsets(cm & m, 5, update);

			break;
		case Combination::greek:
			complete(private_card_mask);

			break;
		case Combination::omaha:
			subsets(private_card_mask & m, 2, complete);

			break;
		case Combination::badugi:
			for (auto k = 4U; k; --k)
				subsets(cm & m, k, update);

			break;
		case Combination::singleton:
			update(cm);

			break;
		}

		return best == none ? Hand{} : Hand{best};
	}

	constexpr std::array<std::uint32_t, rank_count> weights{
		8192,
		8193,
		81920,
		372736,
		581626,
		1613824,
		3751936,
		4235613,
		4624539,
		4629252,
		4476987,
		4667133,
		4837446,
	};

	static constexpr std::uint32_t weight(Mask card_mask) {
		std::uint32_t w{};

		for (auto b : bits(card_mask))
			w += weights[std::countr_zero(b) / suit_count];

		return w;
	}

	static void* reserve(std::size_t size) {
		constexpr std::size_t capacity{1 << 21};
		static std::mutex mutex;
		static std::byte* arena{};
		static std::size_t used{};
		std::lock_guard lock{mutex};

		if (!arena) {
			auto p = std::aligned_alloc(capacity, capacity);

			arena = static_cast<std::byte*>(p);
#ifdef MADV_HUGEPAGE
			if (arena)
				madvise(arena, capacity, MADV_HUGEPAGE);
#endif
		}

		size = (size + 63) / 64 * 64;

		if (!arena || used + size > capacity)
			return ::operator new(size, std::align_val_t{64});

		used += size;

		return arena + used - size;
	}

	template<typename T> static T* allocate(std::size_t count) {
		auto p = static_cast<T*>(reserve(count * sizeof(T)));

		std::uninitialized_value_construct_n(p, count);

		return p;
	}

	static constexpr Mask expand(Mask rank_bits) {
		Mask m{};

		for (auto b : bits(rank_bits))
			m |= 1ULL << std::countr_zero(b) * suit_count;

		return m;
	}

	template<typename F> static void multisets(
			F& f,
			std::size_t count,
			Mask card_mask = {},
			Ordinal o = {},
			std::size_t size = {}
	) {
		auto end = std::min(size + suit_count, count);

		if (size == count)
			f(card_mask);
		else if (o < rank_count)
			for (auto n = size; n <= end; ++n) {
				multisets(f, count, card_mask, o + 1, n);

				card_mask |= mask(to_rank(o)) << n % suit_count;
			}
	}

	static auto pack(std::size_t shift) {
		auto ws = weights;

		std::ranges::sort(ws, std::greater{});

		std::size_t rows{((4 * ws[0] + 3 * ws[1]) >> shift) + 1};
		std::vector<std::vector<std::uint32_t>> columns(rows);
		std::vector<std::size_t> order(rows);
		std::vector<Mask> occupied(1);
		auto f = [&](Mask card_mask) {
			auto w = weight(card_mask);

			columns[w >> shift].push_back(w & ((1U << shift) - 1));
		};
		auto window = [&](std::size_t i) {
			auto w = i / 64;
			auto s = i % 64;

			if (w + 1 >= occupied.size())
				occupied.resize(2 * (w + 1));

			auto m = occupied[w] >> s;

			return s ? m | occupied[w + 1] << (64 - s) : m;
		};
		auto fit = [&](const std::vector<std::uint32_t>& cs) {
			for (std::size_t o{};; o += 64) {
				Mask conflict{};

				for (auto c : cs)
					conflict |= window(o + c);

				if (~conflict)
					return o + std::countr_one(conflict);
			}
		};
		std::vector<std::int32_t> os(rows);
		std::size_t size{};

		for (std::size_t n{5}; n <= 7; ++n)
			multisets(f, n);

		std::iota(order.begin(), order.end(), std::size_t{});
		std::ranges::stable_sort(
			order,
			std::ranges::greater{},
			[&](std::size_t r) {
				return columns[r].size();
			}
		);

		for (auto r : order) {
			auto& cs = columns[r];

			if (cs.empty())
				continue;

			std::ranges::sort(cs);

			auto o = fit(cs);

			for (auto c : cs)
				occupied[(o + c) / 64] |= 1ULL << (o + c) % 64;

			os[r] = static_cast<std::int32_t>(o - (r << shift));
			size = std::max(size, o + cs.back() + 1);
		}

		return std::pair{os, size};
	}

	constinit Table::Layout Table::empty{};

	void Table::build() const {
		static const auto packing = pack(shift);
		std::lock_guard lock{mutex};

		if (layout.load(std::memory_order_relaxed) != &empty)
			return;

		const auto& [offsets, size] = packing;

		if (offsets.size() > row_count || size > entry_count)
			throw std::length_error{"table layout"};

		auto value = [&](Mask card_mask) {
			auto v = lookup.find(card_mask);

			if (!v)
				return none;

			auto w = low ? -*v : *v;

			if (w <= none || w > std::numeric_limits<Entry>::max())
				throw std::out_of_range{"table entry"};

			return static_cast<Entry>(w);
		};
		auto index = [&](Mask card_mask) {
			auto w = weight(card_mask);

			return w + offsets[w >> shift];
		};
		auto increment = [](std::size_t o) {
			auto s = unit + (1ULL << 32 << o % suit_count * 4);

			return weights[o / suit_count] + s;
		};
		auto term = [&](std::size_t i, Mask b) {
			auto t = i ? Mask{} : bias;

			for (auto c : bits(b << 8 * i & lookup.card_mask()))
				t += increment(std::countr_zero(c));

			return t;
		};
		auto l = allocate<Layout>(1);
		auto& [ts, os, vs, fs] = *l;
		std::size_t n{5};
		auto f = [&](Mask cm) {
			auto& v = vs[index(cm)];

			if (n == 5)
				v = value(cm);
			else
				for (auto b : bits(cm))
					v = std::max(v, vs[index(cm ^ b)]);
		};
		auto g = [&](Mask cm) {
			auto in = !(cm & ~lookup.card_mask());

			if (!low && in && vs[index(cm)] == none)
				throw std::logic_error{"table entry"};
		};

		std::ranges::copy(offsets, os.begin());
		std::ranges::fill(vs, none);
		std::ranges::fill(fs, none);

		for (; n <= 7; ++n)
			multisets(f, n);

		auto valid = true;

		for (Mask m{}; m < fs.size(); ++m) {
			auto k = std::popcount(m);

			if (k == 5) {
				fs[m] = value(expand(m));
				valid = valid && fs[m] >= vs[index(expand(m))];
			} else if (k > 5 && k <= 7)
				for (auto b : bits(m))
					fs[m] = std::max(fs[m], fs[m ^ b]);
		}

		for (std::size_t i{}; i < ts.size(); ++i)
			for (std::size_t b{}; b < ts[i].size(); ++b)
				ts[i][b] = term(i, b);

		for (n = 5; n <= 7; ++n)
			multisets(g, n);

		mask = lookup.card_mask();
		suited = valid;
		layout.store(l, std::memory_order_release);
	}

	Mask Table::tally(Mask card_mask) const {
		if (layout.load(std::memory_order_acquire) == &empty)
			build();

		const auto& ts = layout.load(std::memory_order_acquire)->terms;
		Mask t{};

		for (std::size_t i{}; i < ts.size(); ++i)
			t += ts[i][card_mask >> 8 * i & 0xFF];

		return t;
	}

	Hand Table::resolve(Mask card_mask, Mask tally) const {
		if (layout.load(std::memory_order_acquire) == &empty) {
			build();

			return (*this)(card_mask);
		}

		if (tally & few)
			return {};

		return enumerate(card_mask & mask);
	}

	Hand Table::enumerate(Mask card_mask) const {
		return best(
			lookup,
			low,
			Combination::standard,
			card_mask,
			{}
		);
	}

	Hand Evaluator::enumerate(
			Combination combination,
			Mask private_card_mask,
			Mask public_card_mask
	) const {
		return best(
			lookup,
			low,
			combination,
			private_card_mask,
			public_card_mask
		);
	}

	namespace tables {
		const Table standard_high{lookup::standard, false};
		const Table standard_low{lookup::standard2, true};
		const Table short_deck_holdem{lookup::short_deck_holdem, false};
		const Table eight_or_better_low{lookup::eight_or_better, true};
		const Table regular_low{lookup::regular, true};
	}
}
