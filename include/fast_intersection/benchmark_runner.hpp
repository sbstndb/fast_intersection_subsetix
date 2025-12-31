#pragma once

#include "benchmark_suite.hpp"
#include "intersection_strategy.hpp"
#include "mesh_generator.hpp"
#include <benchmark/benchmark.h>
#include <concepts>

namespace fast_intersection {

/**
 * @brief Concept pour une stratégie d'intersection
 */
template<typename T>
concept IntersectionStrategy = requires(T strategy, const Mesh2D& a, const Mesh2D& b) {
    { strategy.intersect(a, b) } -> std::same_as<Mesh2D>;
    { strategy.name() } -> std::convertible_to<const char*>;
};

/**
 * @brief Helper pour exécuter un benchmark avec une stratégie
 *
 * Cette classe contient la logique commune pour tous les benchmarks.
 * Elle est simple et ne dépend pas de ::benchmark::Fixture.
 */
template<IntersectionStrategy Strategy>
class BenchmarkRunner {
public:
    MeshGenerator gen_{42};
    Strategy strategy_;

    /**
     * @brief Exécute un benchmark avec les paramètres donnés
     */
    void run(
        ::benchmark::State& state,
        y_coord_t y_max,
        int intervals_per_line_min,
        int intervals_per_line_max,
        bool use_disjoint,
        bool record_counters = true
    ) {
        auto [a, b] = BenchmarkSuite::generate_meshes(
            gen_, y_max, intervals_per_line_min, intervals_per_line_max, use_disjoint
        );

        for (auto _ : state) {
            auto result = strategy_.intersect(a, b);
            ::benchmark::DoNotOptimize(result);
        }

        state.SetItemsProcessed(state.iterations());

        if (record_counters && !use_disjoint) {
            state.counters["intervals"] = a.total_interval_count() + b.total_interval_count();
            state.counters["lines"] = y_max;
        }
    }
};

} // namespace fast_intersection

// ============================================================================
// BENCHMARKS DE CAS PARTICULIERS
// ============================================================================

template<typename Strategy>
void benchmark_disjoint(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    auto [a, b] = runner.gen_.create_disjoint_rectangles();
    for (auto _ : state) {
        auto result = runner.strategy_.intersect(a, b);
        ::benchmark::DoNotOptimize(result);
    }
    state.SetItemsProcessed(state.iterations());
}

// ============================================================================
// BENCHMARKS DE TAILLE
// ============================================================================

template<typename Strategy>
void benchmark_xsmall(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::xsmall_lines, 1, 4, false);
}

template<typename Strategy>
void benchmark_small(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::small_lines, 1, 4, false);
}

template<typename Strategy>
void benchmark_medium(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::medium_lines, 1, 4, false);
}

template<typename Strategy>
void benchmark_large(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::large_lines, 1, 4, false);
}

template<typename Strategy>
void benchmark_xlarge(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::xlarge_lines, 1, 4, false);
}

// ============================================================================
// BENCHMARKS DE DENSITÉ
// ============================================================================

template<typename Strategy>
void benchmark_density_1(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::medium_lines, 1, 1, false, false);
}

template<typename Strategy>
void benchmark_density_2(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::medium_lines, 2, 2, false, false);
}

template<typename Strategy>
void benchmark_density_3(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::medium_lines, 3, 3, false, false);
}

template<typename Strategy>
void benchmark_density_4(::benchmark::State& state) {
    fast_intersection::BenchmarkRunner<Strategy> runner;
    runner.run(state, fast_intersection::BenchmarkSizes::medium_lines, 4, 4, false, false);
}

namespace fast_intersection {

// ============================================================================
// MACROS D'ENREGISTREMENT SIMPLIFIÉES
// ============================================================================
// Ces macros enregistrent tous les benchmarks pour une stratégie donnée.
// Chaque stratégie nécessite seulement 1 ligne de code !
// ============================================================================

/**
 * @brief Enregistre TOUS les benchmarks pour une stratégie
 *
 * Utilisation:
 *   REGISTER_ALL_BENCHMARKS(MyStrategy, "MyStrategy");
 */
#define REGISTER_ALL_BENCHMARKS(StrategyType, Label) \
    BENCHMARK_TEMPLATE(benchmark_disjoint, StrategyType)->Name(Label "/Disjoint"); \
    BENCHMARK_TEMPLATE(benchmark_xsmall, StrategyType)->Name(Label "/XSmall") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_small, StrategyType)->Name(Label "/Small") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_medium, StrategyType)->Name(Label "/Medium") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_large, StrategyType)->Name(Label "/Large") \
        ->Unit(benchmark::kMillisecond); \
    BENCHMARK_TEMPLATE(benchmark_xlarge, StrategyType)->Name(Label "/XLarge") \
        ->Unit(benchmark::kMillisecond); \
    BENCHMARK_TEMPLATE(benchmark_density_1, StrategyType)->Name(Label "/Density_1") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_density_2, StrategyType)->Name(Label "/Density_2") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_density_3, StrategyType)->Name(Label "/Density_3") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_density_4, StrategyType)->Name(Label "/Density_4") \
        ->Unit(benchmark::kMicrosecond);

/**
 * @brief Enregistre seulement les benchmarks de taille
 */
#define REGISTER_SIZE_BENCHMARKS(StrategyType, Label) \
    BENCHMARK_TEMPLATE(benchmark_disjoint, StrategyType)->Name(Label "/Disjoint"); \
    BENCHMARK_TEMPLATE(benchmark_xsmall, StrategyType)->Name(Label "/XSmall") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_small, StrategyType)->Name(Label "/Small") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_medium, StrategyType)->Name(Label "/Medium") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_large, StrategyType)->Name(Label "/Large") \
        ->Unit(benchmark::kMillisecond); \
    BENCHMARK_TEMPLATE(benchmark_xlarge, StrategyType)->Name(Label "/XLarge") \
        ->Unit(benchmark::kMillisecond);

/**
 * @brief Enregistre seulement les benchmarks de densité
 */
#define REGISTER_DENSITY_BENCHMARKS(StrategyType, Label) \
    BENCHMARK_TEMPLATE(benchmark_density_1, StrategyType)->Name(Label "/Density_1") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_density_2, StrategyType)->Name(Label "/Density_2") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_density_3, StrategyType)->Name(Label "/Density_3") \
        ->Unit(benchmark::kMicrosecond); \
    BENCHMARK_TEMPLATE(benchmark_density_4, StrategyType)->Name(Label "/Density_4") \
        ->Unit(benchmark::kMicrosecond);

} // namespace fast_intersection
