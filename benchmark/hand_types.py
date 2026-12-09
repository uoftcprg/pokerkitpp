from random import Random
from time import perf_counter
from warnings import simplefilter

from pokerkit import (
    BadugiHand,
    Card,
    EightOrBetterLowHand,
    GreekHoldemHand,
    KuhnPokerHand,
    LeducHoldemHand,
    Numeral211HoldemHand,
    OmahaEightOrBetterLowHand,
    OmahaHoldemHand,
    RegularLowHand,
    RhodeIslandHoldemHand,
    ShortDeckHoldemHand,
    StandardBadugiHand,
    StandardHighHand,
    StandardLowHand,
)
import pokerkitpp as pk

HAND_TYPES = (
    (
        'Standard high (2 + 5 cards)',
        pk.evaluator.standard_high,
        StandardHighHand,
        pk.deck.standard,
        2,
        5,
    ),
    (
        'Standard low (5 cards)',
        pk.evaluator.standard_low,
        StandardLowHand,
        pk.deck.standard,
        5,
        0,
    ),
    (
        "Short-deck hold'em (2 + 5 cards)",
        pk.evaluator.short_deck_holdem,
        ShortDeckHoldemHand,
        pk.deck.short_deck_holdem,
        2,
        5,
    ),
    (
        'Eight-or-better low (7 cards)',
        pk.evaluator.eight_or_better_low,
        EightOrBetterLowHand,
        pk.deck.standard,
        7,
        0,
    ),
    (
        'Regular low (7 cards)',
        pk.evaluator.regular_low,
        RegularLowHand,
        pk.deck.standard,
        7,
        0,
    ),
    (
        "Greek hold'em (2 + 5 cards)",
        pk.evaluator.greek,
        GreekHoldemHand,
        pk.deck.standard,
        2,
        5,
    ),
    (
        "Omaha hold'em (4 + 5 cards)",
        pk.evaluator.omaha,
        OmahaHoldemHand,
        pk.deck.standard,
        4,
        5,
    ),
    (
        'Omaha eight-or-better low (4 + 5 cards)',
        pk.evaluator.omaha_eight_or_better_low,
        OmahaEightOrBetterLowHand,
        pk.deck.standard,
        4,
        5,
    ),
    (
        'Badugi (4 cards)',
        pk.evaluator.badugi,
        BadugiHand,
        pk.deck.standard,
        4,
        0,
    ),
    (
        'Standard badugi (4 cards)',
        pk.evaluator.standard_badugi,
        StandardBadugiHand,
        pk.deck.standard,
        4,
        0,
    ),
    (
        'Kuhn poker (1 card)',
        pk.evaluator.kuhn_poker,
        KuhnPokerHand,
        pk.deck.kuhn_poker,
        1,
        0,
    ),
    (
        "Leduc hold'em (1 + 1 cards)",
        pk.evaluator.leduc_holdem,
        LeducHoldemHand,
        pk.deck.leduc_holdem,
        1,
        1,
    ),
    (
        "Rhode Island hold'em (1 + 2 cards)",
        pk.evaluator.rhode_island_holdem,
        RhodeIslandHoldemHand,
        pk.deck.standard,
        1,
        2,
    ),
    (
        "Numeral211 hold'em (1 + 2 cards)",
        pk.evaluator.numeral211_holdem,
        Numeral211HoldemHand,
        pk.deck.numeral211_holdem,
        1,
        2,
    ),
)


def deal(rng, deck, hole_count, board_count):
    cards = rng.sample(deck, hole_count + board_count)

    return sum(cards[:hole_count]), sum(cards[hole_count:])


def parse(mask):
    return tuple(Card.parse(pk.to_string(mask)))


def rate(evaluate, deals, pass_count, run_count):
    best = 0

    for _ in range(run_count):
        start = perf_counter()

        for _ in range(pass_count):
            for hole, board in deals:
                evaluate(hole, board)

        best = max(best, pass_count * len(deals) / (perf_counter() - start))

    return best


def compare(x, y):
    if x is None or y is None:
        return x is None, y is None

    return (x > y) - (x < y)


def main():
    simplefilter('ignore')

    rng = Random(2026)
    check_rng = Random(0)

    for name, evaluate, hand_type, deck, hole_count, board_count in HAND_TYPES:
        deals = [
            deal(rng, deck, hole_count, board_count) for _ in range(100000)
        ]
        cards = [(parse(hole), parse(board)) for hole, board in deals[:10000]]
        from_game = hand_type.from_game_or_none

        print(
            f'{name},PokerKit++ (Python bindings),'
            f'{rate(evaluate, deals, 10, 5):.6g}',
        )
        print(f'{name},PokerKit,{rate(from_game, cards, 1, 3):.6g}')

        xs = [evaluate(hole, board) for hole, board in deals[:2000]]
        ys = [from_game(hole, board) for hole, board in cards[:2000]]

        for _ in range(20000):
            i = check_rng.randrange(2000)
            j = check_rng.randrange(2000)

            assert compare(xs[i], xs[j]) == compare(ys[i], ys[j])


if __name__ == '__main__':
    main()
