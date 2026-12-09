from random import Random
from time import perf_counter
from warnings import simplefilter

from pokerkit import Card, StandardHighHand
from treys import Card as TreysCard, Evaluator
import pokerkitpp as pk

DECK = [r + s for r in '23456789TJQKA' for s in 'cdhs']


def rate(evaluate, hands, run_count):
    best = 0

    for _ in range(run_count):
        start = perf_counter()

        for hand in hands:
            evaluate(hand)

        best = max(best, len(hands) / (perf_counter() - start))

    return best


def main():
    simplefilter('ignore')

    rng = Random(2026)
    hands = [''.join(rng.sample(DECK, 7)) for _ in range(1000000)]
    masks = list(map(pk.to_card_mask, hands))
    treys_hands = [
        [TreysCard.new(h[i:i + 2]) for i in range(0, 14, 2)]
        for h in hands[:200000]
    ]
    pokerkit_hands = [tuple(Card.parse(h)) for h in hands[:20000]]
    treys = Evaluator()

    def evaluate_treys(hand):
        return treys.evaluate(hand[2:], hand[:2])

    print(
        'PokerKit++ (Python bindings),'
        f'{rate(pk.evaluator.standard_high, masks, 5):.6g}',
    )
    print(f'treys,{rate(evaluate_treys, treys_hands, 5):.6g}')
    print(
        'PokerKit,'
        f'{rate(StandardHighHand.from_game, pokerkit_hands, 3):.6g}',
    )


if __name__ == '__main__':
    main()
