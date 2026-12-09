from time import perf_counter
from warnings import simplefilter

from pokerkit import (
    Card,
    Deck,
    StandardHighHand,
    calculate_equities,
    calculate_hand_strength,
    parse_range,
)
import pokerkitpp as pk

EQUITIES = (
    ('AKs vs QQ, preflop', ['AKs', 'QQ'], ''),
    ('AhKh vs QsQd vs JcTc, preflop', ['AhKh', 'QsQd', 'JcTc'], ''),
    (
        'TT+,AQs+,AKo vs 77+,A9s+,KTs+,QJs,AJo+,KQo, preflop',
        ['TT+,AQs+,AKo', '77+,A9s+,KTs+,QJs,AJo+,KQo'],
        '',
    ),
    ('AhKh vs QsQd, flop Qh7h2c', ['AhKh', 'QsQd'], 'Qh7h2c'),
)
STRENGTHS = (
    ('AKs vs 1 random hand, preflop', 'AKs', 1, ''),
    ('AhKh vs 2 random hands, flop Qh7h2c', 'AhKh', 2, 'Qh7h2c'),
    ('72o vs 5 random hands, preflop', '72o', 5, ''),
)


def rate(run_count, calculate, *arguments, **options):
    best = 0

    for _ in range(run_count):
        start = perf_counter()
        result = calculate(*arguments, **options)
        best = max(best, options['sample_count'] / (perf_counter() - start))

    return best, result


def main():
    simplefilter('ignore')

    generator = pk.Generator(0)
    evaluators = [pk.evaluator.standard_high]

    for name, hands, board in EQUITIES:
        a, equities = rate(
            3,
            pk.calculate_equities,
            list(map(pk.parse_range, hands)),
            pk.to_card_mask(board),
            2,
            5,
            pk.deck.standard,
            evaluators,
            sample_count=200000,
            generator=generator,
        )
        b, pokerkit_equities = rate(
            1,
            calculate_equities,
            list(map(parse_range, hands)),
            list(Card.parse(board)),
            2,
            5,
            Deck.STANDARD,
            (StandardHighHand,),
            sample_count=2000,
        )

        print(
            f'equity,"{name}",PokerKit++ (Python bindings),'
            f'{a:.6g},{equities[0]:.6f}',
        )
        print(f'equity,"{name}",PokerKit,{b:.6g},{pokerkit_equities[0]:.6f}')

    for name, hand, opponent_count, board in STRENGTHS:
        a, strength = rate(
            3,
            pk.calculate_hand_strength,
            opponent_count + 1,
            pk.parse_range(hand),
            pk.to_card_mask(board),
            2,
            5,
            pk.deck.standard,
            evaluators,
            sample_count=200000,
            generator=generator,
        )
        b, pokerkit_strength = rate(
            1,
            calculate_hand_strength,
            opponent_count + 1,
            parse_range(hand),
            list(Card.parse(board)),
            2,
            5,
            Deck.STANDARD,
            (StandardHighHand,),
            sample_count=2000,
        )

        print(
            f'strength,"{name}",PokerKit++ (Python bindings),'
            f'{a:.6g},{strength:.6f}',
        )
        print(f'strength,"{name}",PokerKit,{b:.6g},{pokerkit_strength:.6f}')


if __name__ == '__main__':
    main()
