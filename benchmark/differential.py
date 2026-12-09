from random import Random
from sys import argv, stderr
from warnings import simplefilter

from pokerkit import (
    Automation,
    BoardDealing,
    BringInPosting,
    CardBurning,
    CheckingOrCalling,
    ChipsPushing,
    CompletionBettingOrRaisingTo,
    Folding,
    HoleDealing,
    StandingPatOrDiscarding,
)
import pokerkit
import pokerkitpp as pk

GAMES = {
    'FixedLimitTexasHoldem': ((0, [1, 2], 2, 4), 2, 9),
    'HeadsUpFixedLimitTexasHoldem': ((0, [1, 2], 2, 4), 2, 2),
    'NoLimitTexasHoldem': ((0, [1, 2], 2), 2, 9),
    'NoLimitRoyalHoldem': ((0, [1, 2], 2), 2, 6),
    'NoLimitShortDeckHoldem': ((1, [0, 2], 2), 2, 9),
    'PotLimitOmahaHoldem': ((0, [1, 2], 2), 2, 9),
    'FixedLimitOmahaHoldemHighLowSplitEightOrBetter': (
        (0, [1, 2], 2, 4),
        2,
        9,
    ),
    'PotLimitOmahaHoldemHighLowSplitEightOrBetter': ((0, [1, 2], 2), 2, 9),
    'PotLimitBigOHoldemHighLowSplitEightOrBetter': ((0, [1, 2], 2), 2, 9),
    'NoLimitTexasHoldemBombPot': ((2, 2), 2, 9),
    'PotLimitOmahaHoldemBombPot': ((2, 2), 2, 9),
    'PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot': ((2, 2), 2, 9),
    'PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot': ((2, 2), 2, 9),
    'FixedLimitSevenCardStud': ((1, 1, 2, 4), 2, 7),
    'FixedLimitSevenCardStudHighLowSplitEightOrBetter': ((1, 1, 2, 4), 2, 7),
    'FixedLimitSevenCardStudHighLowSplitRegular': ((1, 1, 2, 4), 2, 7),
    'FixedLimitRazz': ((1, 1, 2, 4), 2, 7),
    'NoLimitDeuceToSevenLowballSingleDraw': ((0, [1, 2], 2), 2, 7),
    'NoLimitFiveCardSingleDraw': ((0, [1, 2], 2), 2, 7),
    'FixedLimitDeuceToSevenLowballTripleDraw': ((0, [1, 2], 2, 4), 2, 6),
    'FixedLimitAceToFiveLowballTripleDraw': ((0, [1, 2], 2, 4), 2, 6),
    'FixedLimitBadugi': ((0, [1, 2], 2, 4), 2, 6),
    'FixedLimitBadacey': ((0, [1, 2], 2, 4), 2, 6),
    'KuhnPoker': ((1, 1), 2, 3),
    'LeducHoldem': ((1, 2, 4), 2, 4),
    'RhodeIslandHoldem': ((5, 10, 20), 2, 6),
    'RoyalRhodeIslandHoldem': ((5, 10, 20), 2, 6),
    'Numeral211Holdem': ((5, 10, 20), 2, 6),
}
FLAGS = (
    'open_pair_big_betting_status',
    'full_blind_or_straddle_status',
    'pot_limit_overbetting_status',
)


class Mismatch(Exception):
    pass


class Skip(Exception):
    pass


def masks(cards):
    return [pk.to_card_mask(repr(card)) for card in cards]


def check(what, expected, actual):
    if expected != actual:
        raise Mismatch(f'{what}: PokerKit {expected!r}, PokerKit++ {actual!r}')


def events(s, stacks):
    folded = set()
    won = [0] * len(stacks)
    winners = {}
    totals = {}
    uneven = False
    dealt = 0

    for o in s.operations:
        if isinstance(o, Folding):
            folded.add(o.player_index)
        elif isinstance(o, (HoleDealing, BoardDealing)):
            dealt += len(o.cards)
        elif isinstance(o, CardBurning):
            dealt += 1
        elif isinstance(o, ChipsPushing):
            key = o.pot_index, o.board_index
            shares = {i: x for i, x in enumerate(o.amounts) if x}
            uneven |= len(set(shares.values())) > 1

            winners.setdefault(key, set()).update(shares)
            totals.setdefault(key, set()).add(sum(shares.values()))

            for i, x in shares.items():
                won[i] += x

    paid = [x - y + z for x, y, z in zip(stacks, s.stacks, won)]
    live = {x for i, x in enumerate(paid) if i not in folded}
    showdown = len(stacks) - len(folded) > 1

    return (
        showdown,
        any(x == y for x, y in zip(s.stacks, won)),
        showdown and len(live) > 1,
        any(len(x) > 1 for x in winners.values()),
        uneven or any(len(x) > 1 for x in totals.values()),
        dealt > len(s.deck),
    )


def play(name, rng):
    arguments, low, high = GAMES[name]
    n = rng.randint(low, high)
    big = max(x if isinstance(x, int) else max(x) for x in arguments)

    if rng.random() < 0.5:
        stacks = [rng.choice((20, 50, 100)) * big] * n
    else:
        stacks = [rng.randint(1, 60 * big) for _ in range(n)]

    flags = [rng.random() < 0.2 for _ in FLAGS]
    s = getattr(pokerkit, name).create_state(
        tuple(Automation),
        False,
        *arguments,
        stacks,
        n,
        **dict(zip(FLAGS, flags)),
    )
    p = getattr(pk, name).create_state(False, *arguments, stacks, n, *flags)
    decisions = []

    while s.status:
        r = rng.random()
        i = s.stand_patter_or_discarder_index
        d = {
            'at': len(s.operations),
            'actor': s.actor_index if i is None else i,
            'draw': i is not None,
            'stacks': list(s.stacks),
            'bets': list(s.bets),
        }

        if i is None:
            d['fold'] = s.can_fold()
            d['call'] = s.checking_or_calling_amount
            d['bring_in'] = s.can_post_bring_in()
            d['raise'] = s.can_complete_bet_or_raise_to()

            if d['bring_in']:
                d['bring_in_amount'] = s.effective_bring_in_amount

            if d['raise']:
                d['min'] = s.min_completion_betting_or_raising_to_amount
                d['max'] = s.max_completion_betting_or_raising_to_amount
                d['amount'] = rng.randint(d['min'] - 1, d['max'] + 1)
                d['valid'] = s.can_complete_bet_or_raise_to(d['amount'])

        decisions.append(d)

        if i is not None:
            s.stand_pat_or_discard(
                [c for c in s.hole_cards[i] if rng.random() < 0.3],
            )
        elif d['bring_in'] and r < 0.5:
            s.post_bring_in()
        elif d['fold'] and r < (0.15 if d['call'] else 0.03):
            s.fold()
        elif s.can_check_or_call() and r < 0.65:
            s.check_or_call()
        elif d['raise']:
            x = rng.random()

            if x < 0.5 or (x >= 0.7 and not d['valid']):
                s.complete_bet_or_raise_to(d['min'])
            elif x < 0.7:
                s.complete_bet_or_raise_to(d['max'])
            else:
                s.complete_bet_or_raise_to(d['amount'])
        elif s.can_check_or_call():
            s.check_or_call()
        else:
            s.post_bring_in()

    operations = s.operations
    used = set()
    decisions = {d['at']: d for d in decisions}

    for k, o in enumerate(operations):
        d = decisions.get(k)

        if d is not None:
            check('actor', d['actor'], p.actor())
            check('draw', d['draw'], p.query_draw())
            check('stacks', d['stacks'], p.stacks())
            check('bets', d['bets'], p.bets())

            if not d['draw']:
                check('fold', d['fold'], p.query_fold())
                check('call', d['call'], p.call_amount())
                check('bring in', d['bring_in'], p.query_bring_in())
                check('raise', d['raise'], p.query_raise_to())

                if d['bring_in']:
                    check(
                        'bring-in amount',
                        d['bring_in_amount'],
                        p.bring_in_amount(),
                    )

                if d['raise']:
                    check('min raise', d['min'], p.min_raise_to())
                    check('max raise', d['max'], p.max_raise_to())
                    check(
                        f'raise to {d["amount"]}',
                        d['valid'],
                        p.query_raise_to(d['amount']),
                    )

        if isinstance(o, HoleDealing):
            if k not in used:
                check('dealee', o.player_index, p.dealee())
                p.apply_private_deal(masks(o.cards))
        elif isinstance(o, BoardDealing):
            p.apply_public_deal(masks(o.cards))
        elif isinstance(o, StandingPatOrDiscarding):
            cards = []
            later = set()
            dealing = False

            for j in range(k + 1, len(operations)):
                q = operations[j]

                if isinstance(q, StandingPatOrDiscarding):
                    if dealing:
                        break

                    later.update(q.cards)
                elif isinstance(q, HoleDealing):
                    dealing = True

                    if q.player_index == o.player_index:
                        if len(cards) < len(o.cards):
                            cards.extend(q.cards)
                            used.add(j)
                elif not isinstance(q, CardBurning):
                    break

            if later & set(cards):
                raise Skip

            p.apply_draw(masks(o.cards))

            if cards:
                check('dealee', o.player_index, p.dealee())
                p.apply_private_deal(masks(cards))
        elif isinstance(o, Folding):
            p.apply_fold()
        elif isinstance(o, CheckingOrCalling):
            p.apply_call()
        elif isinstance(o, BringInPosting):
            p.apply_bring_in()
        elif isinstance(o, CompletionBettingOrRaisingTo):
            p.apply_raise_to(o.amount)

    check('status', False, p.status())
    check('payoffs', list(s.payoffs), p.payoffs())
    check('final stacks', list(s.stacks), p.stacks())

    return len(decisions), events(s, stacks)


def main():
    simplefilter('ignore')

    seed = int(argv[1])

    for name in GAMES:
        rng = Random(f'{name}/{seed}')
        hands = decisions = skips = 0
        counts = [0] * 6
        mismatches = []

        for h in range(500):
            try:
                decision_count, flags = play(name, rng)
                hands += 1
                decisions += decision_count

                for i, flag in enumerate(flags):
                    counts[i] += flag
            except Skip:
                skips += 1
            except Exception as e:
                mismatches.append(f'hand {h}: {e!r}')

        print(
            name,
            seed,
            hands,
            decisions,
            skips,
            len(mismatches),
            *counts,
            sep=',',
        )

        for mismatch in mismatches[:5]:
            print(mismatch, file=stderr)


if __name__ == '__main__':
    main()
