from time import perf_counter
from warnings import simplefilter

from pokerkit import (
    BadugiHand,
    Card,
    Deck,
    EightOrBetterLowHand,
    OmahaEightOrBetterLowHand,
    OmahaHoldemHand,
    RegularLowHand,
    ShortDeckHoldemHand,
    StandardHighHand,
    StandardLowHand,
    calculate_equities,
)
import pokerkitpp as pk

VARIANTS = (
    (
        "Texas hold'em",
        'AsKs vs 1 random hand',
        'AsKs',
        2,
        2,
        5,
        pk.deck.standard,
        [pk.evaluator.standard_high],
        Deck.STANDARD,
        [StandardHighHand],
    ),
    (
        "Short-deck hold'em",
        'AsKs vs 1 random hand',
        'AsKs',
        2,
        2,
        5,
        pk.deck.short_deck_holdem,
        [pk.evaluator.short_deck_holdem],
        Deck.SHORT_DECK_HOLDEM,
        [ShortDeckHoldemHand],
    ),
    (
        "Omaha hold'em",
        'AsKsQdJd vs 1 random hand',
        'AsKsQdJd',
        2,
        4,
        5,
        pk.deck.standard,
        [pk.evaluator.omaha],
        Deck.STANDARD,
        [OmahaHoldemHand],
    ),
    (
        'Omaha hi/lo-8',
        'AsAd2s3d vs 1 random hand',
        'AsAd2s3d',
        2,
        4,
        5,
        pk.deck.standard,
        [pk.evaluator.omaha, pk.evaluator.omaha_eight_or_better_low],
        Deck.STANDARD,
        [OmahaHoldemHand, OmahaEightOrBetterLowHand],
    ),
    (
        'Seven card stud',
        'AsAhKd vs 2 random hands',
        'AsAhKd',
        3,
        7,
        0,
        pk.deck.standard,
        [pk.evaluator.standard_high],
        Deck.STANDARD,
        [StandardHighHand],
    ),
    (
        'Seven card stud hi/lo-8',
        'As2s3d vs 2 random hands',
        'As2s3d',
        3,
        7,
        0,
        pk.deck.standard,
        [pk.evaluator.standard_high, pk.evaluator.eight_or_better_low],
        Deck.STANDARD,
        [StandardHighHand, EightOrBetterLowHand],
    ),
    (
        'Razz',
        'As2s3d vs 2 random hands',
        'As2s3d',
        3,
        7,
        0,
        pk.deck.standard,
        [pk.evaluator.regular_low],
        Deck.STANDARD,
        [RegularLowHand],
    ),
    (
        '2-7 lowball draw',
        '2s3d4c7h vs 1 random hand',
        '2s3d4c7h',
        2,
        5,
        0,
        pk.deck.standard,
        [pk.evaluator.standard_low],
        Deck.STANDARD,
        [StandardLowHand],
    ),
    (
        'Badugi',
        'As2d3c vs 1 random hand',
        'As2d3c',
        2,
        4,
        0,
        pk.deck.standard,
        [pk.evaluator.badugi],
        Deck.STANDARD,
        [BadugiHand],
    ),
)


def rate(calculate, *arguments, **options):
    best = 0

    for _ in range(3):
        start = perf_counter()
        equities = calculate(*arguments, **options)
        best = max(best, options['sample_count'] / (perf_counter() - start))

    return f'{best:.6g},{equities[0]:.6f}'


def main():
    simplefilter('ignore')

    generator = pk.Generator(0)

    for (
            variant,
            name,
            cards,
            player_count,
            hole_count,
            board_count,
            deck,
            evaluators,
            pokerkit_deck,
            hand_types,
    ) in VARIANTS:
        a = rate(
            pk.calculate_equities,
            [[pk.to_card_mask(cards)]] + [[0]] * (player_count - 1),
            0,
            hole_count,
            board_count,
            deck,
            evaluators,
            sample_count=1000000,
            generator=generator,
        )
        b = rate(
            calculate_equities,
            [[list(Card.parse(cards))]] + [[[]]] * (player_count - 1),
            [],
            hole_count,
            board_count,
            pokerkit_deck,
            hand_types,
            sample_count=2000,
        )

        print(f'{variant},{name},PokerKit++ (Python bindings),{a}')
        print(f'{variant},{name},PokerKit,{b}')


if __name__ == '__main__':
    main()
