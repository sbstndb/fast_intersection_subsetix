#pragma once

#include "benchmark_config.hpp"
#include "mesh_generator.hpp"
#include <array>
#include <string_view>
#include <utility>

namespace fast_intersection {

/**
 * @brief Type de benchmark
 */
enum class BenchmarkType {
    Size,       // Variation du nombre de lignes
    Density,    // Variation du nombre d'intervalles par ligne
    Special     // Cas particuliers (disjoint, etc.)
};

/**
 * @brief Paramètres pour un benchmark individuel
 */
struct BenchmarkCase {
    std::string_view name;           // Nom du benchmark
    BenchmarkType type;              // Type de benchmark
    y_coord_t y_max;                 // Nombre de lignes
    int intervals_per_line_min = 1;  // Min intervals par ligne
    int intervals_per_line_max = 4;  // Max intervals par ligne
    bool use_disjoint = false;       // Cas spécial disjoint

    // Helper pour créer un cas de taille
    consteval static BenchmarkCase size(std::string_view name, y_coord_t y_max) {
        return {name, BenchmarkType::Size, y_max, 1, 4, false};
    }

    // Helper pour créer un cas de densité
    consteval static BenchmarkCase density(std::string_view name, int intervals_per_line) {
        return {name, BenchmarkType::Density, BenchmarkSizes::medium_lines,
                intervals_per_line, intervals_per_line, false};
    }

    // Helper pour créer un cas spécial
    consteval static BenchmarkCase special(std::string_view name) {
        return {name, BenchmarkType::Special, 0, 1, 4, true};
    }
};

/**
 * @brief Collection de benchmarks configurables
 *
 * Cette classe définit TOUTES les suites de benchmarks possibles.
 * Pour ajouter un nouveau type de benchmark, ajoutez-le ici.
 */
class BenchmarkSuite {
public:
    /**
     * @brief Génère une paire de meshes pour un cas de benchmark donné
     */
    static std::pair<Mesh2D, Mesh2D> generate_meshes(
        MeshGenerator& gen,
        y_coord_t y_max,
        int intervals_per_line_min,
        int intervals_per_line_max,
        bool use_disjoint
    ) {
        if (use_disjoint) {
            return gen.create_disjoint_rectangles();
        }

        auto params = BenchmarkSizes::params_for_size(y_max);
        params.intervals_per_line_min = intervals_per_line_min;
        params.intervals_per_line_max = intervals_per_line_max;

        auto a = gen.create_random_geometry(params);
        params.seed = 123;  // Seed différent pour B
        auto b = gen.create_random_geometry(params);

        return {std::move(a), std::move(b)};
    }
};

} // namespace fast_intersection
