echo task,scenario,implementation,samples_per_second,estimate > benchmark/results/equity.csv
benchmark/equity >> benchmark/results/equity.csv
python3 benchmark/equity.py >> benchmark/results/equity.csv
