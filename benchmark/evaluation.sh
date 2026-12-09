echo implementation,evaluations_per_second > benchmark/results/evaluation.csv
benchmark/evaluation >> benchmark/results/evaluation.csv
python3 benchmark/evaluation.py >> benchmark/results/evaluation.csv
