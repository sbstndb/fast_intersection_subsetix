#include "fast_intersection/naive_intersection.hpp"
#include "fast_intersection/benchmark_template.hpp"
#include <benchmark/benchmark.h>

using namespace fast_intersection;

// ============================================================================
// GÉNÉRATION DES BENCHMARKS POUR LA STRATÉGIE NAÏVE
// ============================================================================

// Génère tous les benchmarks de taille pour Naive
DEFINE_SIZE_BENCHMARKS(NaiveBenchmark);

// Génère les benchmarks de densité pour Naive
DEFINE_DENSITY_BENCHMARKS(NaiveBenchmark);

BENCHMARK_MAIN();
