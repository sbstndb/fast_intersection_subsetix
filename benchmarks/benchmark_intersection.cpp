#include "fast_intersection/naive_intersection.hpp"
#include "fast_intersection/benchmark_runner.hpp"
#include <benchmark/benchmark.h>

// ============================================================================
// Enregistrement des benchmarks pour chaque stratégie
// ============================================================================
// Pour ajouter une nouvelle stratégie, il suffit d'ajouter une ligne :
//   REGISTER_ALL_BENCHMARKS(NewStrategy, "NewStrategy");
// ============================================================================

// Enregistre TOUS les benchmarks pour Naive (tailles + densités)
REGISTER_ALL_BENCHMARKS(fast_intersection::NaiveIntersectionStrategy, "Naive");

BENCHMARK_MAIN();
