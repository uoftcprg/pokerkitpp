from copy import copy, deepcopy
from subprocess import run
from sys import argv
from time import perf_counter
from warnings import simplefilter
import random

import pokerkit
import pokerkitpp as pk

GAMES = {
    'KuhnPoker': ((1, 1), 2),
    'LeducHoldem': ((1, 2, 4), 13),
    'RoyalRhodeIslandHoldem': ((5, 10, 20), 205),
}
AUTOMATIONS = tuple(pokerkit.Automation)


class PokerKitPP:
    implementation = 'PokerKit++ (Python bindings)'

    def __init__(self, name, seed):
        _, self.stack = GAMES[name]
        self.game = getattr(pk, name)(True)
        self.generator = pk.Generator(seed)
        self.ranks_only = name != 'RoyalRhodeIslandHoldem'
        self.copy = copy

    def new_state(self):
        return self.game(self.stack, 2, self.generator)

    def card(self, mask):
        name = pk.to_string(mask)

        return name[0] if self.ranks_only else name

    def status(self, s):
        return s.status()

    def payoff(self, s, i):
        return s.payoff(i)

    def actor(self, s):
        return s.actor()

    def hole(self, s, p):
        return self.card(s.private_card_mask(p))

    def board(self, s, board, mask):
        new_mask = s.public_card_mask()

        if new_mask != mask:
            cards = new_mask & ~mask

            while cards:
                card = cards & -cards
                board += self.card(card)
                cards ^= card

        return board, new_mask, new_mask.bit_count()

    def actions(self, s):
        actions = ''

        if s.query_fold() and s.call_amount():
            actions += 'f'

        if s.query_call():
            actions += 'c'

        if s.query_raise_to():
            actions += 'r'

        return actions

    def apply(self, s, action):
        if action == 'f':
            s.apply_fold()
        elif action == 'c':
            s.apply_call()
        else:
            s.apply_raise_to()


class PokerKit:
    implementation = 'PokerKit'

    def __init__(self, name, seed):
        self.arguments, self.stack = GAMES[name]
        self.game = getattr(pokerkit, name)
        self.ranks_only = name != 'RoyalRhodeIslandHoldem'
        self.copy = deepcopy

        random.seed(seed)

    def new_state(self):
        return self.game.create_state(
            AUTOMATIONS,
            True,
            *self.arguments,
            self.stack,
            2,
        )

    def card(self, card):
        return card.rank.value if self.ranks_only else repr(card)

    def status(self, s):
        return s.status

    def payoff(self, s, i):
        return s.payoffs[i]

    def actor(self, s):
        return s.actor_index

    def hole(self, s, p):
        return self.card(s.hole_cards[p][0])

    def board(self, s, board, mask):
        cards = s.board_cards

        return ''.join(self.card(card[0]) for card in cards), 0, len(cards)

    def actions(self, s):
        actions = ''

        if s.can_fold() and s.checking_or_calling_amount:
            actions += 'f'

        if s.can_check_or_call():
            actions += 'c'

        if s.can_complete_bet_or_raise_to():
            actions += 'r'

        return actions

    def apply(self, s, action):
        if action == 'f':
            s.fold()
        elif action == 'c':
            s.check_or_call()
        else:
            s.complete_bet_or_raise_to()


class Trainer:
    def __init__(self, engine, seed):
        self.engine = engine
        self.random = random.Random(seed)
        self.nodes = {}
        self.visit_count = 0

    def node(self, s, actor, history, board, mask):
        e = self.engine
        board, mask, count = e.board(s, board, mask)

        while history.count('/') < count:
            history += '/'

        key = f'{e.hole(s, actor)}:{board}:{history}'
        node = self.nodes.get(key)

        if node is None:
            actions = e.actions(s)
            node = self.nodes[key] = (
                actions,
                [0.0] * len(actions),
                [0.0] * len(actions),
            )

        return node, history, board, mask

    def strategy(self, regrets):
        positives = [r if r > 0 else 0.0 for r in regrets]
        total = sum(positives)

        if total > 0:
            return [x / total for x in positives]

        return [1 / len(regrets)] * len(regrets)

    def sample(self, q):
        r = self.random.random()
        i = 0

        while i + 1 < len(q) and r >= q[i]:
            r -= q[i]
            i += 1

        return i

    def external(self, s, player, history, board, mask):
        e = self.engine
        self.visit_count += 1

        if not e.status(s):
            return e.payoff(s, player)

        actor = e.actor(s)
        node, history, board, mask = self.node(
            s,
            actor,
            history,
            board,
            mask,
        )
        actions, regrets, sums = node
        count = len(actions)
        sigma = self.strategy(regrets)

        if actor == player:
            values = []

            for i, a in enumerate(actions):
                t = e.copy(s) if i + 1 < count else s

                e.apply(t, a)
                values.append(
                    self.external(t, player, history + a, board, mask),
                )

            value = sum(x * y for x, y in zip(sigma, values))

            for i in range(count):
                regrets[i] += values[i] - value

            return value

        for i in range(count):
            sums[i] += sigma[i]

        a = actions[self.sample(sigma)]

        e.apply(s, a)

        return self.external(s, player, history + a, board, mask)

    def outcome(
            self,
            s,
            player,
            history,
            board,
            mask,
            reach,
            opponent_reach,
            sample_reach,
    ):
        e = self.engine
        self.visit_count += 1

        if not e.status(s):
            return e.payoff(s, player)

        actor = e.actor(s)
        node, history, board, mask = self.node(
            s,
            actor,
            history,
            board,
            mask,
        )
        actions, regrets, sums = node
        count = len(actions)
        sigma = self.strategy(regrets)

        if actor == player:
            q = [0.6 / count + 0.4 * x for x in sigma]
        else:
            q = sigma

        i = self.sample(q)
        a = actions[i]

        e.apply(s, a)

        child_value = self.outcome(
            s,
            player,
            history + a,
            board,
            mask,
            reach * sigma[i] if actor == player else reach,
            opponent_reach if actor == player else opponent_reach * sigma[i],
            sample_reach * q[i],
        ) / q[i]
        value = sigma[i] * child_value

        if actor == player:
            weight = opponent_reach / sample_reach

            for j in range(count):
                regret = (child_value if j == i else 0.0) - value
                regrets[j] += regret * weight
                sums[j] += reach * sigma[j] / sample_reach

        return value

    def exploitability(self, name):
        lines = []

        for key, (actions, _, sums) in self.nodes.items():
            lines.append(f'{key} {actions} {" ".join(map(repr, sums))}\n')

        output = run(
            ['benchmark/exploitability', name],
            input=''.join(lines),
            capture_output=True,
            check=True,
            text=True,
        ).stdout

        return float(output)


def main():
    simplefilter('ignore')

    implementation, name, algorithm, seed = argv[1:]
    engines = {'pokerkitpp': PokerKitPP, 'pokerkit': PokerKit}
    engine = engines[implementation](name, int(seed))
    trainer = Trainer(engine, int(seed))
    steps_per_decade = 5 if name == 'RoyalRhodeIslandHoldem' else 10
    timeout = 3600

    def checkpoint(k):
        return 0.001 * 10 ** (k / steps_per_decade)

    elapsed = 0
    k = 0
    t = 0
    start = perf_counter()

    while True:
        s = engine.new_state()

        if algorithm == 'outcome':
            trainer.outcome(s, t % 2, '', '', 0, 1.0, 1.0, 1.0)
        else:
            trainer.external(s, t % 2, '', '', 0)

        t += 1
        time = elapsed + perf_counter() - start

        if time < checkpoint(k) and time < timeout:
            continue

        while checkpoint(k + 1) <= time:
            k += 1

        nominal_time = checkpoint(k) if time < timeout else timeout

        print(
            name,
            algorithm,
            engine.implementation,
            seed,
            f'{nominal_time:.9g}',
            f'{time:.9g}',
            t,
            trainer.visit_count,
            f'{trainer.exploitability(name):.12g}',
            sep=',',
        )

        k += 1

        if time >= timeout:
            break

        elapsed = time
        start = perf_counter()


if __name__ == '__main__':
    main()
