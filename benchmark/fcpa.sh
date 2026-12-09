echo game,implementation,players,hands_per_second,actions_per_hand > benchmark/results/fcpa.csv
benchmark/fcpa >> benchmark/results/fcpa.csv
python3 benchmark/fcpa.py >> benchmark/results/fcpa.csv
