from random import Random
from statistics import median
from time import perf_counter
from warnings import simplefilter

import pokerkit
import pokerkitpp as pk
import pyspiel

GAMES = (
    ('FixedLimitTexasHoldem', (0, [1, 2], 2, 4), 200, 6),
    ('HeadsUpFixedLimitTexasHoldem', (0, [1, 2], 2, 4), 200, 2),
    ('NoLimitTexasHoldem', (0, [1, 2], 2), 200, 6),
    ('NoLimitRoyalHoldem', (0, [1, 2], 2), 200, 4),
    ('NoLimitShortDeckHoldem', (1, [0, 2], 2), 200, 6),
    ('PotLimitOmahaHoldem', (0, [1, 2], 2), 200, 6),
    (
        'FixedLimitOmahaHoldemHighLowSplitEightOrBetter',
        (0, [1, 2], 2, 4),
        200,
        6,
    ),
    ('PotLimitOmahaHoldemHighLowSplitEightOrBetter', (0, [1, 2], 2), 200, 6),
    ('PotLimitBigOHoldemHighLowSplitEightOrBetter', (0, [1, 2], 2), 200, 6),
    ('NoLimitTexasHoldemBombPot', (2, 2), 200, 6),
    ('PotLimitOmahaHoldemBombPot', (2, 2), 200, 6),
    ('PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot', (2, 2), 200, 6),
    ('PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot', (2, 2), 200, 6),
    ('FixedLimitSevenCardStud', (1, 1, 2, 4), 200, 6),
    (
        'FixedLimitSevenCardStudHighLowSplitEightOrBetter',
        (1, 1, 2, 4),
        200,
        6,
    ),
    ('FixedLimitSevenCardStudHighLowSplitRegular', (1, 1, 2, 4), 200, 6),
    ('FixedLimitRazz', (1, 1, 2, 4), 200, 6),
    ('NoLimitDeuceToSevenLowballSingleDraw', (0, [1, 2], 2), 200, 6),
    ('NoLimitFiveCardSingleDraw', (0, [1, 2], 2), 200, 6),
    ('FixedLimitDeuceToSevenLowballTripleDraw', (0, [1, 2], 2, 4), 200, 6),
    ('FixedLimitAceToFiveLowballTripleDraw', (0, [1, 2], 2, 4), 200, 6),
    ('FixedLimitBadugi', (0, [1, 2], 2, 4), 200, 6),
    ('FixedLimitBadacey', (0, [1, 2], 2, 4), 200, 6),
    ('KuhnPoker', (1, 1), 2, 2),
    ('LeducHoldem', (1, 2, 4), 13, 2),
    ('RhodeIslandHoldem', (5, 10, 20), 155, 2),
    ('RoyalRhodeIslandHoldem', (5, 10, 20), 155, 2),
    ('Numeral211Holdem', (5, 10, 20), 205, 2),
)
OPENSPIEL_GAME = (
    'universal_poker(betting=nolimit,numPlayers=6,numRounds=4,'
    'blind=1 2 0 0 0 0,firstPlayer=3 1 1 1,numSuits=4,numRanks=13,'
    'numHoleCards=2,numBoardCards=0 3 1 1,stack=200 200 200 200 200 200,'
    'bettingAbstraction=fullgame)'
)
FOLD = 0
CALL = 1


def play_pokerkitpp(hand_count, name, arguments, stack, player_count):
    game = getattr(pk, name)(True, *arguments)
    generator = pk.Generator(0)
    rng = Random(0)
    action_count = 0

    for _ in range(hand_count):
        s = game(stack, player_count, generator)

        while s.status():
            r = rng.random()
            raise_ = s.query_raise_to()

            if s.query_draw():
                hole = s.private_card_mask(s.actor())
                masks = [1 << i for i in range(64) if hole >> i & 1]
                s.apply_draw([m for m in masks if rng.random() < 0.2])
            elif s.query_bring_in() and r < 0.5:
                s.apply_bring_in()
            elif s.call_amount() and r < 0.3:
                s.apply_fold()
            elif s.query_call() and (r < 0.8 or not raise_):
                s.apply_call()
            elif not raise_:
                s.apply_bring_in()
            elif r < 0.95:
                s.apply_raise_to()
            else:
                s.apply_raise_to(s.max_raise_to())

            action_count += 1

    return action_count


def play_pokerkit(hand_count, name, arguments, stack, player_count):
    automations = tuple(pokerkit.Automation)
    game = getattr(pokerkit, name)(automations, False, *arguments)
    rng = Random(0)
    action_count = 0

    for _ in range(hand_count):
        s = game(stack, player_count)

        while s.status:
            r = rng.random()
            raise_ = s.can_complete_bet_or_raise_to()

            if s.can_stand_pat_or_discard():
                hole = s.hole_cards[s.stand_patter_or_discarder_index]
                s.stand_pat_or_discard([c for c in hole if rng.random() < 0.2])
            elif s.can_post_bring_in() and r < 0.5:
                s.post_bring_in()
            elif s.checking_or_calling_amount and r < 0.3:
                s.fold()
            elif s.can_check_or_call() and (r < 0.8 or not raise_):
                s.check_or_call()
            elif not raise_:
                s.post_bring_in()
            elif r < 0.95:
                s.complete_bet_or_raise_to()
            else:
                s.complete_bet_or_raise_to(
                    s.max_completion_betting_or_raising_to_amount,
                )

            action_count += 1

    return action_count


def play_openspiel(hand_count):
    game = pyspiel.load_game(OPENSPIEL_GAME)
    rng = Random(0)
    action_count = 0

    for _ in range(hand_count):
        s = game.new_initial_state()

        while not s.is_terminal():
            actions = s.legal_actions()

            if s.is_chance_node():
                s.apply_action(actions[int(rng.random() * len(actions))])

                continue

            r = rng.random()

            if actions[0] == FOLD and r < 0.3:
                s.apply_action(FOLD)
            elif r < 0.8 or actions[-1] == CALL:
                s.apply_action(CALL)
            elif r < 0.95:
                s.apply_action(actions[actions.index(CALL) + 1])
            else:
                s.apply_action(actions[-1])

            action_count += 1

    return action_count


def run(play, hand_count, *arguments):
    times = []
    action_count = 0

    for _ in range(5):
        start = perf_counter()
        action_count += play(hand_count, *arguments)

        times.append(perf_counter() - start)

    return hand_count / median(times), action_count / 5 / hand_count


def main():
    simplefilter('ignore')

    for implementation, play, hand_count in (
            ('PokerKit++ (Python bindings)', play_pokerkitpp, 20000),
            ('PokerKit', play_pokerkit, 300),
    ):
        for name, arguments, stack, player_count in GAMES:
            rate, actions = run(
                play,
                hand_count,
                name,
                arguments,
                stack,
                player_count,
            )

            print(
                f'{name},{implementation},{player_count},'
                f'{rate:.6g},{actions:.4g}',
            )

    rate, actions = run(play_openspiel, 5000)

    print(f'NoLimitTexasHoldem,OpenSpiel,6,{rate:.6g},{actions:.4g}')


if __name__ == '__main__':
    main()
