#!/bin/bash
mkdir -p logs results
chmod +x scripts/get_specs.sh
./scripts/get_specs.sh | tee logs/specs_member3.md

echo "tier,threads,nx,t_serial_s,t_omp_s,speedup,efficiency,karp_flatt" > results/phase1_scaling.csv

for p in 1 2 4 8; do
    ./bin/smogcast_omp $p S 48 3 | tee logs/tierS_p${p}.txt | grep "^CSV_OMP" | cut -d',' -f2- >> results/phase1_scaling.csv
done

for p in 1 2 4 8; do
    ./bin/smogcast_omp $p M 6 3 | tee logs/tierM_p${p}.txt | grep "^CSV_OMP" | cut -d',' -f2- >> results/phase1_scaling.csv
done

./bin/smogcast_omp 4 L 1 2 | tee logs/tierL_p4.txt | grep "^CSV_OMP" | cut -d',' -f2- >> results/phase1_scaling.csv
./bin/smogcast_omp 4 X 1 1 | tee logs/tierXL_p4.txt | grep "^CSV_OMP" | cut -d',' -f2- >> results/phase1_scaling.csv

echo "tier,nx,total_steps,best_t_serial_s,bandwidth_gbps,proj_48h_16m_s" > results/serial_baseline.csv
./bin/smogcast_serial S 48 3 | tee logs/serial_S.txt | grep "^CSV_SERIAL" | cut -d',' -f2- >> results/serial_baseline.csv
./bin/smogcast_serial M 6 3  | tee logs/serial_M.txt | grep "^CSV_SERIAL" | cut -d',' -f2- >> results/serial_baseline.csv
./bin/smogcast_serial L 1 2  | tee logs/serial_L.txt | grep "^CSV_SERIAL" | cut -d',' -f2- >> results/serial_baseline.csv
./bin/smogcast_serial X 1 1  | tee logs/serial_XL.txt | grep "^CSV_SERIAL" | cut -d',' -f2- >> results/serial_baseline.csv

echo "Done! All CSVs saved in results/ and logs saved in logs/"
