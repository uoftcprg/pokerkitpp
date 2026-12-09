echo hand_type,implementation,evaluations_per_second > benchmark/results/hand_types.csv
benchmark/hand_types >> benchmark/results/hand_types.csv
python3 benchmark/hand_types.py >> benchmark/results/hand_types.csv
