CC = gcc
CFLAGS = -O3 -march=native -Wall -Wextra
LDFLAGS = -lm

# Targets
all: particle_oop particle_dod particle_dod_branchless particle_dod_simd benchmark benchmark2 benchmark_unpredictable benchmark3 game_oop matrix_naive benchmark_matrix

particle_oop: particle_oop.c
	$(CC) $(CFLAGS) -o particle_oop particle_oop.c $(LDFLAGS)

particle_dod: particle_dod.c
	$(CC) $(CFLAGS) -o particle_dod particle_dod.c $(LDFLAGS)

particle_dod_branchless: particle_dod_branchless.c
	$(CC) $(CFLAGS) -o particle_dod_branchless particle_dod_branchless.c $(LDFLAGS)

benchmark: benchmark.c
	$(CC) $(CFLAGS) -o benchmark benchmark.c $(LDFLAGS)

benchmark2: benchmark2.c
	$(CC) $(CFLAGS) -o benchmark2 benchmark2.c $(LDFLAGS)

benchmark_unpredictable: benchmark_unpredictable.c
	$(CC) $(CFLAGS) -o benchmark_unpredictable benchmark_unpredictable.c $(LDFLAGS)

particle_dod_simd: particle_dod_simd.c
	$(CC) $(CFLAGS) -o particle_dod_simd particle_dod_simd.c $(LDFLAGS)

benchmark3: benchmark3.c
	$(CC) $(CFLAGS) -o benchmark3 benchmark3.c $(LDFLAGS)

game_oop: game_oop.c
	$(CC) $(CFLAGS) -o game_oop game_oop.c $(LDFLAGS)

game_ecs_simple: game_ecs_simple.c
	$(CC) $(CFLAGS) -o game_ecs_simple game_ecs_simple.c $(LDFLAGS)

game_ecs_archetypes: game_ecs_archetypes.c
	$(CC) $(CFLAGS) -o game_ecs_archetypes game_ecs_archetypes.c $(LDFLAGS)

benchmark_ecs: benchmark_ecs.c
	$(CC) $(CFLAGS) -o benchmark_ecs benchmark_ecs.c $(LDFLAGS)

matrix_naive: matrix_naive.c
	$(CC) $(CFLAGS) -o matrix_naive matrix_naive.c $(LDFLAGS)

benchmark_matrix: benchmark_matrix.c matrix_naive.c
	$(CC) $(CFLAGS) -o benchmark_matrix benchmark_matrix.c matrix_naive.c $(LDFLAGS)

# Run individual benchmarks
run_oop: particle_oop
	./particle_oop

run_dod: particle_dod
	./particle_dod

run_branchless: particle_dod_branchless
	./particle_dod_branchless

# Run comparison
compare: all
	@echo "Running OOP vs DoD comparison..."
	./benchmark

compare_all: all
	@echo "Running complete comparison (OOP vs DoD vs Branchless)..."
	./benchmark2

clean:
	rm -f particle_oop particle_dod particle_dod_branchless benchmark benchmark2 matrix_naive benchmark_matrix *.o

.PHONY: all clean run_oop run_dod compare
