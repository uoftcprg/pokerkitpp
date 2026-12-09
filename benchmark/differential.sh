echo game,seed,hands,decisions,skips,mismatches,showdowns,all_ins,side_pots,shared_pots,odd_chips,empty_decks > benchmark/results/differential.csv

for seed in $(seq 100 159); do
	python3 benchmark/differential.py $seed >> benchmark/results/differential.csv
done
