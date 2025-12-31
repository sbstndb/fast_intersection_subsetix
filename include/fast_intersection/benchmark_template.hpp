#pragma once

#include "benchmark_config.hpp"
#include "mesh_generator.hpp"
#include <benchmark/benchmark.h>

namespace fast_intersection {

/**
 * @brief Fixture de benchmark pour la stratégie Naïve
 */
class NaiveBenchmark : public ::benchmark::Fixture {
protected:
    MeshGenerator gen_{42};
    NaiveIntersectionStrategy strategy_;

    void SetUp(const ::benchmark::State& /* state */) override {}
    void TearDown(const ::benchmark::State& /* state */) override {}

    [[nodiscard]] auto generate_pair(y_coord_t y_max) {
        auto params = BenchmarkSizes::params_for_size(y_max);
        auto a = gen_.create_random_geometry(params);
        params.seed = 123;
        auto b = gen_.create_random_geometry(params);
        return std::make_pair(std::move(a), std::move(b));
    }
};

// Macros pour définir les benchmarks de taille
#define DEFINE_SIZE_BENCHMARKS(StrategyName) \
    BENCHMARK_F(StrategyName, Disjoint)(::benchmark::State& state) { \
        MeshGenerator gen(42); \
        NaiveIntersectionStrategy strategy; \
        auto [a, b] = gen.create_disjoint_rectangles(); \
        for (auto _ : state) { \
            auto result = strategy.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
    } \
    \
    BENCHMARK_F(StrategyName, Size_XSmall)(::benchmark::State& state) { \
        auto [a, b] = generate_pair(BenchmarkSizes::xsmall_lines); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
        state.counters["intervals"] = a.total_interval_count() + b.total_interval_count(); \
        state.counters["lines"] = BenchmarkSizes::xsmall_lines; \
    } \
    \
    BENCHMARK_F(StrategyName, Size_Small)(::benchmark::State& state) { \
        auto [a, b] = generate_pair(BenchmarkSizes::small_lines); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
        state.counters["intervals"] = a.total_interval_count() + b.total_interval_count(); \
        state.counters["lines"] = BenchmarkSizes::small_lines; \
    } \
    \
    BENCHMARK_F(StrategyName, Size_Medium)(::benchmark::State& state) { \
        auto [a, b] = generate_pair(BenchmarkSizes::medium_lines); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
        state.counters["intervals"] = a.total_interval_count() + b.total_interval_count(); \
        state.counters["lines"] = BenchmarkSizes::medium_lines; \
    } \
    \
    BENCHMARK_F(StrategyName, Size_Large)(::benchmark::State& state) { \
        auto [a, b] = generate_pair(BenchmarkSizes::large_lines); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
        state.counters["intervals"] = a.total_interval_count() + b.total_interval_count(); \
        state.counters["lines"] = BenchmarkSizes::large_lines; \
    } \
    \
    BENCHMARK_F(StrategyName, Size_XLarge)(::benchmark::State& state) { \
        auto [a, b] = generate_pair(BenchmarkSizes::xlarge_lines); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
        state.counters["intervals"] = a.total_interval_count() + b.total_interval_count(); \
        state.counters["lines"] = BenchmarkSizes::xlarge_lines; \
    }

// Macros pour définir les benchmarks de densité
#define DEFINE_DENSITY_BENCHMARKS(StrategyName) \
    BENCHMARK_F(StrategyName, Density_1)(::benchmark::State& state) { \
        auto params = BenchmarkSizes::params_for_size(BenchmarkSizes::medium_lines); \
        params.intervals_per_line_min = 1; \
        params.intervals_per_line_max = 1; \
        auto a = gen_.create_random_geometry(params); \
        params.seed = 123; \
        auto b = gen_.create_random_geometry(params); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
    } \
    \
    BENCHMARK_F(StrategyName, Density_2)(::benchmark::State& state) { \
        auto params = BenchmarkSizes::params_for_size(BenchmarkSizes::medium_lines); \
        params.intervals_per_line_min = 2; \
        params.intervals_per_line_max = 2; \
        auto a = gen_.create_random_geometry(params); \
        params.seed = 123; \
        auto b = gen_.create_random_geometry(params); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
    } \
    \
    BENCHMARK_F(StrategyName, Density_3)(::benchmark::State& state) { \
        auto params = BenchmarkSizes::params_for_size(BenchmarkSizes::medium_lines); \
        params.intervals_per_line_min = 3; \
        params.intervals_per_line_max = 3; \
        auto a = gen_.create_random_geometry(params); \
        params.seed = 123; \
        auto b = gen_.create_random_geometry(params); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
    } \
    \
    BENCHMARK_F(StrategyName, Density_4)(::benchmark::State& state) { \
        auto params = BenchmarkSizes::params_for_size(BenchmarkSizes::medium_lines); \
        params.intervals_per_line_min = 4; \
        params.intervals_per_line_max = 4; \
        auto a = gen_.create_random_geometry(params); \
        params.seed = 123; \
        auto b = gen_.create_random_geometry(params); \
        for (auto _ : state) { \
            auto result = strategy_.intersect(a, b); \
            ::benchmark::DoNotOptimize(result); \
        } \
        state.SetItemsProcessed(state.iterations()); \
    }

} // namespace fast_intersection
