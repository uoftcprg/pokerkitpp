echo variant,scenario,implementation,samples_per_second,estimate > benchmark/results/equity_variants.csv
python3 benchmark/equity_variants.py >> benchmark/results/equity_variants.csv
