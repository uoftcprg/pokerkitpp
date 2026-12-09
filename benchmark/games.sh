echo game,implementation,players,hands_per_second,actions_per_hand > benchmark/results/games.csv
benchmark/games >> benchmark/results/games.csv
python3 benchmark/games.py >> benchmark/results/games.csv
