echo lookup,sets,hands,strengths,mismatches > benchmark/results/verify_lookups.csv
benchmark/verify_lookups | python3 benchmark/verify_lookups.py >> benchmark/results/verify_lookups.csv
