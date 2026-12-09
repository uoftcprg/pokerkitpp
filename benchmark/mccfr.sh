directory=$(mktemp -d)

for seed in 0 1 2 3 4; do
	for game in KuhnPoker LeducHoldem RoyalRhodeIslandHoldem; do
		for algorithm in external outcome; do
			name=$directory/$game-$algorithm

			benchmark/mccfr $game $algorithm $seed > $name-cpp-$seed.csv &
			python3 benchmark/mccfr.py pokerkitpp $game $algorithm $seed > $name-pokerkitpp-$seed.csv &
			python3 benchmark/mccfr.py pokerkit $game $algorithm $seed > $name-pokerkit-$seed.csv &
		done

		wait
	done
done

echo game,algorithm,implementation,seed,nominal_time,time,iterations,visits,exploitability > benchmark/results/mccfr.csv
cat $directory/*.csv >> benchmark/results/mccfr.csv
rm -r $directory
