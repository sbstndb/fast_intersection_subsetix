#pragma once

#include "mesh_generator.hpp"

namespace fast_intersection {

/**
 * @brief Configuration des tailles de benchmarks
 *
 * Tailles avec facteur 10 entre chaque niveau
 */
struct BenchmarkSizes {
    // Nombre de lignes Y pour chaque taille
    static constexpr y_coord_t xsmall_lines = 10;
    static constexpr y_coord_t small_lines = 100;
    static constexpr y_coord_t medium_lines = 1000;
    static constexpr y_coord_t large_lines = 10000;
    static constexpr y_coord_t xlarge_lines = 100000;

    /**
     * @brief Retourne les paramètres par défaut pour une taille donnée
     */
    [[nodiscard]] static RandomGeometryParams params_for_size(y_coord_t y_max) {
        auto params = RandomGeometryParams::default_params();
        params.y_max = y_max;
        return params;
    }
};

} // namespace fast_intersection
