from sys import stdin

from pokerkit import (
    BadugiHand,
    Card,
    EightOrBetterLowHand,
    KuhnPokerHand,
    LeducHoldemHand,
    Numeral211HoldemHand,
    RegularLowHand,
    RhodeIslandHoldemHand,
    ShortDeckHoldemHand,
    StandardBadugiHand,
    StandardHighHand,
    StandardLowHand,
)
import pokerkitpp as pk

LOOKUPS = (
    ('standard', StandardHighHand, pk.evaluator.standard_high),
    ('standard2', StandardLowHand, pk.evaluator.standard_low),
    (
        'short_deck_holdem',
        ShortDeckHoldemHand,
        pk.evaluator.short_deck_holdem,
    ),
    (
        'eight_or_better',
        EightOrBetterLowHand,
        pk.evaluator.eight_or_better_low,
    ),
    ('regular', RegularLowHand, pk.evaluator.regular_low),
    ('badugi', BadugiHand, pk.evaluator.badugi),
    ('standard_badugi', StandardBadugiHand, pk.evaluator.standard_badugi),
    ('kuhn_poker', KuhnPokerHand, pk.evaluator.kuhn_poker),
    ('leduc_holdem', LeducHoldemHand, pk.evaluator.leduc_holdem),
    (
        'rhode_island_holdem',
        RhodeIslandHoldemHand,
        pk.evaluator.rhode_island_holdem,
    ),
    (
        'numeral211_holdem',
        Numeral211HoldemHand,
        pk.evaluator.numeral211_holdem,
    ),
)


def entry_index(hand_type, cards):
    try:
        return hand_type(cards).entry.index
    except ValueError:
        return None


def main():
    set_count = 0
    hand_counts = [0] * len(LOOKUPS)
    mismatch_counts = [0] * len(LOOKUPS)
    pairs = [set() for _ in LOOKUPS]

    for line in stdin:
        mask, *values = line.split()
        cards = tuple(Card.parse(pk.to_string(int(mask))))
        set_count += 1

        for i, (_, hand_type, _) in enumerate(LOOKUPS):
            index = entry_index(hand_type, cards)
            value = None if values[i] == '-' else int(values[i])

            if index is None or value is None:
                mismatch_counts[i] += (index is None) != (value is None)
            else:
                hand_counts[i] += 1

                pairs[i].add((index, value))

    for i, (name, hand_type, evaluator) in enumerate(LOOKUPS):
        indices = [index for index, _ in sorted(pairs[i])]
        values = [value for _, value in sorted(pairs[i])]
        mismatch_counts[i] += hand_type.low != evaluator.low
        mismatch_counts[i] += len(set(indices)) != len(indices)
        mismatch_counts[i] += any(x >= y for x, y in zip(values, values[1:]))

        print(
            name,
            set_count,
            hand_counts[i],
            len(pairs[i]),
            mismatch_counts[i],
            sep=',',
        )


if __name__ == '__main__':
    main()
