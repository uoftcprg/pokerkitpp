from statistics import median
from time import perf_counter

import pyspiel

GAME = (
    'universal_poker(betting=nolimit,numPlayers=6,numRounds=4,'
    'blind=1 2 0 0 0 0,firstPlayer=3 1 1 1,numSuits=4,numRanks=13,'
    'numHoleCards=2,numBoardCards=0 3 1 1,stack=200 200 200 200 200 200,'
    'bettingAbstraction=fcpa)'
)
HAND_COUNT = 20000


def bots(i):
    return [pyspiel.make_uniform_random_bot(j, 6 * i + j) for j in range(6)]


def main():
    game = pyspiel.load_game(GAME)
    times = []

    for i in range(5):
        players = bots(i)
        start = perf_counter()

        for seed in range(HAND_COUNT):
            pyspiel.evaluate_bots(game.new_initial_state(), players, seed)

        times.append(perf_counter() - start)

    players = bots(0)
    action_count = 0

    for seed in range(HAND_COUNT):
        s = game.new_initial_state()

        pyspiel.evaluate_bots(s, players, seed)

        action_count += sum(a.player >= 0 for a in s.full_history())

    print(
        'NoLimitTexasHoldem,OpenSpiel (C++ loop),6,'
        f'{HAND_COUNT / median(times):.6g},{action_count / HAND_COUNT:.4g}',
    )


if __name__ == '__main__':
    main()
