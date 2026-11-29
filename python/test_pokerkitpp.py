from copy import copy, deepcopy
from datetime import time
from importlib.util import find_spec
from io import BytesIO
from math import inf
from random import Random
from unittest import main, skipUnless, TestCase

import pokerkitpp as pk


def play(state, rng):
    while state.status():
        r = rng.random()

        if state.query_draw():
            hole = state.private_card_mask(state.actor())
            masks = [1 << i for i in range(64) if hole >> i & 1]
            state.apply_draw([m for m in masks if rng.random() < 0.5])
        elif state.query_bring_in() and r < 0.5:
            state.apply_bring_in()
        elif state.query_fold() and state.call_amount() and r < 0.1:
            state.apply_fold()
        elif state.query_call() and r < 0.7:
            state.apply_call()
        elif state.query_raise_to() and r < 0.85:
            state.apply_raise_to()
        elif state.query_raise_to():
            state.apply_raise_to(state.max_raise_to())
        elif state.query_call():
            state.apply_call()
        else:
            state.apply_bring_in()

    return state


GAMES = (
    pk.FixedLimitTexasHoldem(True, 0, [1, 2], 2, 4),
    pk.HeadsUpFixedLimitTexasHoldem(True, 0, [1, 2], 2, 4),
    pk.NoLimitTexasHoldem(True, 0, [1, 2], 2),
    pk.NoLimitRoyalHoldem(True, 0, [1, 2], 2),
    pk.NoLimitShortDeckHoldem(True, 1, [0, 2], 2),
    pk.PotLimitOmahaHoldem(True, 0, [1, 2], 2),
    pk.FixedLimitOmahaHoldemHighLowSplitEightOrBetter(
        True,
        0,
        [1, 2],
        2,
        4,
    ),
    pk.PotLimitOmahaHoldemHighLowSplitEightOrBetter(True, 0, [1, 2], 2),
    pk.PotLimitBigOHoldemHighLowSplitEightOrBetter(True, 0, [1, 2], 2),
    pk.NoLimitTexasHoldemBombPot(True, 2, 2),
    pk.PotLimitOmahaHoldemBombPot(True, 2, 2),
    pk.PotLimitOmahaHoldemHighLowSplitEightOrBetterBombPot(True, 2, 2),
    pk.PotLimitBigOHoldemHighLowSplitEightOrBetterBombPot(True, 2, 2),
    pk.FixedLimitSevenCardStud(True, 1, 1, 2, 4),
    pk.FixedLimitSevenCardStudHighLowSplitEightOrBetter(True, 1, 1, 2, 4),
    pk.FixedLimitSevenCardStudHighLowSplitRegular(True, 1, 1, 2, 4),
    pk.FixedLimitRazz(True, 1, 1, 2, 4),
    pk.NoLimitDeuceToSevenLowballSingleDraw(True, 0, [1, 2], 2),
    pk.NoLimitFiveCardSingleDraw(True, 0, [1, 2], 2),
    pk.FixedLimitDeuceToSevenLowballTripleDraw(True, 0, [1, 2], 2, 4),
    pk.FixedLimitAceToFiveLowballTripleDraw(True, 0, [1, 2], 2, 4),
    pk.FixedLimitBadugi(True, 0, [1, 2], 2, 4),
    pk.FixedLimitBadacey(True, 0, [1, 2], 2, 4),
    pk.KuhnPoker(True),
    pk.LeducHoldem(True),
    pk.RhodeIslandHoldem(True),
    pk.RoyalRhodeIslandHoldem(True),
    pk.Numeral211Holdem(True),
)


class CardTestCase(TestCase):
    def test_cards(self):
        masks = pk.to_card_masks('AcKd')

        self.assertEqual(len(masks), 2)
        self.assertEqual(pk.to_card_mask('AcKd'), masks[0] | masks[1])
        self.assertEqual(pk.to_string(masks[0] | masks[1]), 'AcKd')
        self.assertEqual(pk.to_card_masks(''), [])
        self.assertEqual(len(pk.deck.standard), 52)
        self.assertEqual(len(pk.deck.royal_poker), 20)

        for raw_cards in ('Ac2', 'Xc', 'A?', '??'):
            with self.assertRaises(ValueError):
                pk.to_card_masks(raw_cards)

        with self.assertRaises(ValueError):
            pk.to_string(1 << 60)

    def test_evaluator(self):
        e = pk.evaluator.standard_high

        self.assertFalse(e.low)
        self.assertEqual(e.combination, pk.Combination.standard)
        self.assertGreater(
            e(pk.to_card_mask('AcAd'), pk.to_card_mask('AhAsKc')),
            e(pk.to_card_mask('KcKd'), pk.to_card_mask('KhKsAc')),
        )
        self.assertIsNone(e(pk.to_card_mask('AcAd'), 0))
        self.assertEqual(e, pk.evaluator.standard_high)
        self.assertNotEqual(e, pk.evaluator.standard_low)


class StateTestCase(TestCase):
    def test_no_limit_texas_holdem(self):
        s = pk.NoLimitTexasHoldem.create_state(
            False,
            500,
            [1000, 2000],
            2000,
            [1125600, 2000000, 553500],
            3,
        )

        self.assertEqual(s.bets(), [1000, 2000, 0])
        self.assertEqual(s.dealee(), 0)
        self.assertIsNone(s.actor())

        s.apply_private_deal('Ac2d')
        s.apply_private_deal(pk.to_card_masks('5h7s'))
        s.apply_private_deal('7h6h')

        self.assertEqual(s.actor(), 2)
        self.assertTrue(s.query_fold())
        self.assertEqual(s.call_amount(), 2000)
        self.assertEqual(s.min_raise_to(), 4000)
        self.assertEqual(s.max_raise_to(), 553000)
        self.assertIsNone(s.bring_in_amount())

        with self.assertRaises(pk.Transgression):
            s.apply_raise_to(553001)

        s.apply_raise_to(7000)
        s.apply_raise_to(23000)
        s.apply_fold()
        s.apply_call()
        s.apply_public_deal('Jc3d5c')
        s.apply_raise_to(35000)
        s.apply_call()
        s.apply_public_deal('4h')
        s.apply_raise_to(90000)
        s.apply_raise_to(232600)
        s.apply_raise_to(1067100)
        s.apply_call()

        self.assertTrue(s.status())
        self.assertIsNone(s.actor())
        self.assertEqual(s.public_deal_count(), 1)

        s.apply_public_deal('Jh')

        self.assertFalse(s.status())
        self.assertIsNone(s.street_index())
        self.assertEqual(s.stacks(), [572100, 1997500, 1109500])
        self.assertEqual(s.payoffs(), [-553500, -2500, 556000])
        self.assertEqual(s.pot(), 0)
        self.assertEqual(s.statuses(), [True, False, True])

        with self.assertRaises(pk.Transgression):
            s.apply_call()

        with self.assertRaises(IndexError):
            s.stack(3)

    def test_custom(self):
        streets = [
            pk.Street(
                [pk.Face.down, pk.Face.up],
                0,
                False,
                pk.Open.low_card,
                2,
            ),
            pk.Street([], 1, False, pk.Open.position, 4, 1),
        ]
        s = pk.State(
            pk.Limit.fixed,
            streets,
            pk.deck.standard,
            [pk.evaluator.standard_high],
            [1, 1],
            [],
            1,
            [50, 50],
            False,
        )

        self.assertEqual(s.limit(), pk.Limit.fixed)
        self.assertEqual(s.streets()[1].max_bet_raise_count, 1)
        self.assertIsNone(s.streets()[0].max_bet_raise_count)
        self.assertEqual(s.streets()[0].private_deal_faces[1], pk.Face.up)
        self.assertEqual(s.antes(), [1, 1])
        self.assertEqual(s.blind_straddles(), [0, 0])
        self.assertEqual(s.bring_in(), 1)
        self.assertFalse(s.automate() or s.record())
        self.assertEqual(s.player_count(), 2)
        self.assertEqual(pk.State.max_player_count, 64)

        s.apply_private_deal('2cAh')
        s.apply_private_deal('3c4h')

        self.assertEqual(s.up_card_mask(0), pk.to_card_mask('Ah'))
        self.assertTrue(s.query_bring_in())
        self.assertFalse(s.query_fold())

        with self.assertRaises(ValueError):
            pk.State(
                pk.Limit.no,
                [],
                pk.deck.standard,
                [pk.evaluator.standard_high],
                [],
                [],
                0,
                [1, 1],
                False,
            )

    def test_copy(self):
        game = pk.NoLimitTexasHoldem(True, 0, [1, 2], 2)
        s = game(100, 3, pk.Generator(0))
        t = copy(s)
        u = deepcopy(s)
        t.apply_fold()

        self.assertEqual(s.actor(), u.actor())
        self.assertNotEqual(s.actor(), t.actor())
        self.assertEqual(s.private_card_mask(0), t.private_card_mask(0))

    def test_draw(self):
        s = pk.FixedLimitBadugi.create_state(False, 0, [1, 2], 2, 4, 100, 2)

        s.apply_private_deal('Ac2d3h4s')
        s.apply_private_deal('KcKdKhKs')
        s.apply_call()
        s.apply_call()

        self.assertEqual(s.actor(), 0)
        self.assertTrue(s.query_draw())
        self.assertFalse(s.query_draw('Kc'))

        s.apply_draw()
        s.apply_draw('KcKd')

        self.assertEqual(s.dealee(), 1)
        self.assertEqual(s.muck_card_mask(), pk.to_card_mask('KcKd'))

        s.apply_private_deal('QcQd')

        self.assertEqual(
            s.private_card_mask(1),
            pk.to_card_mask('QcQdKhKs'),
        )
        self.assertIsNotNone(s.hand(1))

    def test_rules(self):
        s = pk.NoLimitTexasHoldem.create_state(
            False,
            0,
            [1, 2],
            2,
            [100, 1, 100],
            3,
            full_blind_straddle=True,
        )

        self.assertTrue(s.full_blind_straddle())

        for cards in ('AcAd', 'KcKd', 'QcQd'):
            s.apply_private_deal(cards)

        self.assertEqual(s.call_amount(), 2)

    def test_games(self):
        rng = Random(0)
        generator = pk.Generator(0)

        for game in GAMES:
            n = 2 if len(game.deck) < 40 else 4
            hands = set()

            for _ in range(20):
                s = play(game(200, n, generator), rng)

                self.assertFalse(s.status())
                self.assertLessEqual(sum(s.payoffs()), 0)

                hands.add(s.private_card_mask(0))

            self.assertGreater(len(hands), 1)

        k = pk.KuhnPoker(False)

        self.assertEqual(k.antes(2), [1, 1])
        self.assertEqual(k.small_bet(), 1)
        self.assertEqual(k().starting_stacks(), [2, 2])
        self.assertEqual(k(5, 3).starting_stacks(), [5, 5, 5])
        self.assertEqual(pk.LeducHoldem.create_state(False).antes(), [1, 1])
        self.assertEqual(
            pk.Numeral211Holdem(False)().starting_stacks(),
            [205, 205],
        )

        f = pk.FixedLimitTexasHoldem(False, 0, [1, 2], 2, 4)

        self.assertEqual(f.limit, pk.Limit.fixed)
        self.assertEqual(f.blind_straddles(3), [1, 2, 0])
        self.assertTrue(f.button_status())
        self.assertEqual(f.max_private_card_count(), 2)
        self.assertEqual(f.max_public_card_count(), 5)
        self.assertEqual(f.streets[0].max_bet_raise_count, 5)

        with self.assertRaises(RuntimeError):
            f.min_bet()

        self.assertEqual(pk.Values([3])(2), [3, 0])
        self.assertEqual(pk.Values(3)(2), [3, 3])

        p = pk.Poker(
            False,
            pk.Limit.no,
            [pk.Street([pk.Face.down] * 2, 5, False, pk.Open.position, 2)],
            pk.deck.standard,
            [pk.evaluator.standard_high],
            0,
            [1, 2],
            0,
        )

        self.assertEqual(p(100, 3).bets(), [1, 2, 0])


class HandHistoryTestCase(TestCase):
    def test_from_game_state(self):
        game = pk.NoLimitTexasHoldem(False, 500, [1000, 2000], 2000)
        s = game([1125600, 2000000, 553500], 3, True)

        for cards in ('Ac2d', '5h7s', '7h6h'):
            s.apply_private_deal(cards)

        s.apply_raise_to(7000)
        s.apply_raise_to(23000)
        s.apply_fold()
        s.apply_call()

        ops = s.operations()

        self.assertEqual(len(ops), 10)
        self.assertEqual(ops[0].action, pk.Action.private_deal)
        self.assertEqual(ops[0].card_mask, pk.to_card_mask('Ac'))
        self.assertEqual(ops[6].action, pk.Action.raise_to)
        self.assertEqual(ops[6].player_index, 2)
        self.assertEqual(ops[6].amount, 7000)

        hh = pk.HandHistory.from_game_state(game, s)

        self.assertEqual(hh.variant, 'NT')
        self.assertEqual(hh.min_bet, 2000)
        self.assertIsNone(hh.small_bet)
        self.assertEqual(hh.antes, [500, 500, 500])
        self.assertEqual(
            hh.actions[-4:],
            ['p3 cbr 7000', 'p1 cbr 23000', 'p2 f', 'p3 cc'],
        )

        hh.players = ['Phil Ivey', 'Patrik Antonius', 'Tom Dwan']
        hh.time = time(12, 54, 53)
        hh.hand = 12
        hh.table = 'Final'
        hh.user_defined_fields = [('_sponsors', "['', 'GGPoker', '']")]

        self.assertEqual(hh.time, time(12, 54, 53))

        text = hh.dumps()

        self.assertIn("\ntime = 12:54:53\n", text)
        self.assertIn("\nhand = 12\n", text)
        self.assertIn("\ntable = 'Final'\n", text)
        self.assertTrue(text.endswith("\n_sponsors = ['', 'GGPoker', '']"))

        fp = BytesIO()
        hh.dump(fp)

        self.assertEqual(fp.getvalue().decode(), text)

        fp = BytesIO()
        pk.HandHistory.dump_all([hh, hh], fp)

        self.assertEqual(
            fp.getvalue().decode(),
            pk.HandHistory.dumps_all([hh, hh]),
        )
        self.assertTrue(fp.getvalue().startswith(b'[1]\nvariant'))

        hh.time = None

        self.assertNotIn('time =', hh.dumps())

        with self.assertRaises(ValueError):
            pk.HandHistory.from_game_state(game, game(100, 2))

        k = pk.KuhnPoker(False)

        with self.assertRaises(ValueError):
            pk.HandHistory.from_game_state(k, k(2, 2, True))

    def test_heads_up(self):
        game = pk.HeadsUpFixedLimitTexasHoldem(False, 0, [1, 2], 2, 4)
        hh = pk.HandHistory.from_game_state(game, game(100, 2, True))

        self.assertEqual(hh.variant, 'FT')
        self.assertEqual(hh.max_completion_betting_or_raising_count, inf)

    @skipUnless(find_spec('pokerkit'), 'PokerKit is not installed.')
    def test_pokerkit(self):
        from warnings import catch_warnings, simplefilter

        from pokerkit import HandHistory

        rng = Random(1)
        generator = pk.Generator(1)
        count = 0

        for game in GAMES:
            for _ in range(10):
                s = play(game(200, 3, generator, True), rng)

                try:
                    hh = pk.HandHistory.from_game_state(game, s)
                except ValueError:
                    break

                count += 1

                with catch_warnings():
                    simplefilter('ignore')

                    state = list(HandHistory.loads(hh.dumps()))[-1]

                self.assertFalse(state.status)
                self.assertEqual(list(state.stacks), s.stacks())

        self.assertEqual(count, 180)


class AnalysisTestCase(TestCase):
    HIGH = [pk.evaluator.standard_high]

    def equities(self, raw_ranges, raw_board, sample_count, **kwargs):
        return pk.calculate_equities(
            [pk.parse_range(r) for r in raw_ranges],
            pk.to_card_mask(raw_board),
            2,
            5,
            pk.deck.standard,
            self.HIGH,
            sample_count=sample_count,
            **kwargs,
        )

    def test_parse_range(self):
        masks = {pk.to_card_mask(f'A{s}K{s}') for s in 'cdhs'}

        self.assertEqual(pk.parse_range('AKs'), masks)
        self.assertEqual(len(pk.parse_range('JJ+')), 24)
        self.assertEqual(len(pk.parse_range('QT+')), 32)
        self.assertEqual(len(pk.parse_range('JTs-KQs')), 12)
        self.assertEqual(
            len(pk.parse_range('7s8s 27         AK', 'ATs+')),
            45,
        )
        self.assertEqual(len(pk.parse_range('99+;2h7s')), 37)
        self.assertEqual(pk.ranks.standard, '23456789TJQKA')
        self.assertEqual(
            len(pk.parse_range('AA+', rank_order=pk.ranks.regular)),
            78,
        )

        for raw_range in ('A2-A5', '1d', 'AsK', 'AKx'):
            with self.assertRaises(ValueError):
                pk.parse_range(raw_range)

        with self.assertRaises(ValueError):
            pk.parse_range('22+', rank_order=pk.ranks.short_deck_holdem)

        with self.assertRaises(ValueError):
            pk.parse_range('AK', rank_order='AKX')

    def test_calculate_equities(self):
        generator = pk.Generator(0)
        equities = self.equities(('AA', '22'), '', 100000, generator=generator)

        self.assertAlmostEqual(sum(equities), 1)
        self.assertAlmostEqual(equities[0], 0.8222, delta=0.01)
        self.assertEqual(
            self.equities(('2h2c', '3h3c', 'AhKh'), '3s3d4c', 1000),
            [0, 1, 0],
        )
        self.assertEqual(
            self.equities(('3d3h', '3c3s'), 'Tc8d6h4s', 1000),
            [0.5, 0.5],
        )
        self.assertEqual(
            pk.calculate_equities(
                [
                    [pk.to_card_mask('AcAd2s3s')],
                    [pk.to_card_mask('KcKd4s5s')],
                ],
                pk.to_card_mask('KhQdJc9s8h'),
                4,
                5,
                pk.deck.standard,
                [pk.evaluator.omaha, pk.evaluator.omaha_eight_or_better_low],
                sample_count=1,
            ),
            [0, 1],
        )

        with self.assertRaises(ValueError):
            self.equities(('AsKs', 'AsQs'), '', 10)

        with self.assertRaises(ValueError):
            self.equities(('AA', 'KK'), '', 0)

    def test_calculate_hand_strength(self):
        generator = pk.Generator(0)

        def strength(raw_range, raw_board, sample_count):
            return pk.calculate_hand_strength(
                2,
                pk.parse_range(raw_range),
                pk.to_card_mask(raw_board),
                2,
                5,
                pk.deck.standard,
                self.HIGH,
                sample_count=sample_count,
                generator=generator,
            )

        self.assertEqual(strength('3h3c', '3s3d2c2h', 1000), 1)
        self.assertEqual(strength('AsKs', 'QsJsTs', 1000), 1)
        self.assertAlmostEqual(strength('AKs', '', 100000), 0.67, delta=0.01)

    def test_calculate_icm(self):
        self.assertEqual(
            pk.calculate_icm([70, 30], [50, 30, 20]),
            (45.17857142857143, 32.25, 22.571428571428573),
        )
        self.assertEqual(pk.calculate_icm([50, 30, 20], [100, 100]), (40, 40))
        self.assertEqual(
            pk.calculate_icm([50, 30, 20], [100, 0, 100]),
            (40, 20, 40),
        )
        self.assertEqual(pk.calculate_icm([10], [0, 0]), (5, 5))
        self.assertEqual(pk.calculate_icm(iter([10]), ()), ())

        with self.assertRaises(ValueError):
            pk.calculate_icm([10], [1, -1])

    @skipUnless(find_spec('pokerkit'), 'PokerKit is not installed.')
    def test_pokerkit(self):
        from pokerkit import calculate_icm, parse_range, RankOrder

        def masks(range_):
            return {
                sum(
                    1 << 'A23456789TJQK'.index(c.rank) * 4
                    + 'cdhs'.index(c.suit)
                    for c in cards
                )
                for cards in range_
            }

        raw_ranges = (
            'JJ', 'AK', 'QJs', 'AKo', 'JJ+', 'QT+', 'JTs+', 'JTo+', 'JJ-TT',
            'JTs-KQs', 'AsKh', '4s5h;2s3s', '22+', 'A2+', 'K9o+', '54s-T9s',
            '22-77', 'AA+', 'JJs', 'JJo', '10s9s', 'A2s+, KTo+ 66-88',
        )

        for raw_range in raw_ranges:
            for order in (RankOrder.STANDARD, RankOrder.REGULAR):
                self.assertEqual(
                    pk.parse_range(raw_range, rank_order=''.join(order)),
                    masks(parse_range(raw_range, rank_order=order)),
                )

        rng = Random(0)

        for i in range(200):
            n = rng.randint(1, 6)
            values = rng.randint if i % 2 else rng.uniform
            chips = [values(1, 1000) for _ in range(n)]
            payouts = [rng.randint(1, 100) for _ in range(rng.randint(0, n))]

            self.assertEqual(
                pk.calculate_icm(payouts, chips),
                calculate_icm(payouts, chips),
            )


if __name__ == '__main__':
    main()
