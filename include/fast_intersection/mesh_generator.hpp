#pragma once

#include "mesh_2d.hpp"
#include <random>
#include <cstdint>

namespace fast_intersection {

/**
 * @brief Paramètres de configuration pour la génération de géométries aléatoires
 */
struct RandomGeometryParams {
    y_coord_t y_min;           ///< Borne Y minimale du mesh
    y_coord_t y_max;           ///< Borne Y maximale du mesh
    coord_t x_min;             ///< Borne X minimale du mesh
    coord_t x_max;             ///< Borne X maximale du mesh

    uint32_t seed;             ///< Seed pour le générateur aléatoire

    /// Pour géométrie par intervalles aléatoires :
    int intervals_per_line_min;  ///< Nombre min d'intervalles par ligne (1-4)
    int intervals_per_line_max;  ///< Nombre max d'intervalles par ligne (1-4)
    float gap_probability;       ///< Probabilité qu'une ligne soit vide [0, 1]
    float min_interval_length;   ///< Longueur minimale d'un intervalle
    float max_gap_length;        ///< Longueur maximale du vide entre intervalles

    /// Valeurs par défaut
    static RandomGeometryParams default_params() {
        return RandomGeometryParams{
            .y_min = 0,
            .y_max = 100,
            .x_min = 0.0f,
            .x_max = 1000.0f,
            .seed = 42,
            .intervals_per_line_min = 1,
            .intervals_per_line_max = 4,
            .gap_probability = 0.1f,
            .min_interval_length = 5.0f,
            .max_gap_length = 50.0f
        };
    }
};

/**
 * @brief Générateur de meshes 2D pour les tests et benchmarks
 */
class MeshGenerator {
public:
    // =========================================================================
    // CONSTRUCTEUR
    // =========================================================================

    explicit MeshGenerator(uint32_t seed = 42)
        : rng_(seed)
    {}

    // =========================================================================
    // GÉNÉRATION DE FORMES SIMPLES
    // =========================================================================

    /**
     * @brief Génère un rectangle plein aligné sur les axes
     *
     * @param x_min, x_min Bornes X (semi-ouvert: [x_min, x_max[)
     * @param y_min, y_max Bornes Y (inclusives)
     */
    [[nodiscard]] static Mesh2D create_rectangle(
        coord_t x_min, coord_t x_max,
        y_coord_t y_min, y_coord_t y_max)
    {
        Mesh2D result;
        for (y_coord_t y = y_min; y <= y_max; ++y) {
            result.add_interval(y, Interval{x_min, x_max});
        }
        result.normalize();
        return result;
    }

    /**
     * @brief Génère un rectangle avec un trou rectangulaire au centre
     */
    [[nodiscard]] static Mesh2D create_rectangle_with_hole(
        coord_t x_min, coord_t x_max,
        y_coord_t y_min, y_coord_t y_max,
        coord_t hole_x_min, coord_t hole_x_max,
        y_coord_t hole_y_min, y_coord_t hole_y_max)
    {
        Mesh2D result;
        for (y_coord_t y = y_min; y <= y_max; ++y) {
            if (y < hole_y_min || y > hole_y_max) {
                // Ligne sans trou
                result.add_interval(y, Interval{x_min, x_max});
            } else {
                // Ligne avec trou : deux intervalles
                result.add_interval(y, Interval{x_min, hole_x_min});
                result.add_interval(y, Interval{hole_x_max, x_max});
            }
        }
        result.normalize();
        return result;
    }

    /**
     * @brief Génère un mesh vide
     */
    [[nodiscard]] static Mesh2D create_empty() {
        return Mesh2D{};
    }

    // =========================================================================
    // GÉNÉRATION ALÉATOIRE
    // =========================================================================

    /**
     * @brief Génère une géométrie avec n intervalles aléatoires par ligne
     *
     * Le mesh généré est contenu dans les bornes rectangulaires spécifiées.
     * Chaque ligne contient entre intervals_per_line_min et intervals_per_line_max
     * intervalles, dont les positions de début et fin sont aléatoires.
     *
     * @param params Paramètres de génération
     * @return Mesh2D généré
     */
    [[nodiscard]] Mesh2D create_random_geometry(const RandomGeometryParams& params) {
        Mesh2D result;

        std::uniform_int_distribution<int> count_dist(
            params.intervals_per_line_min,
            params.intervals_per_line_max);
        std::bernoulli_distribution gap_dist(params.gap_probability);

        for (y_coord_t y = params.y_min; y <= params.y_max; ++y) {
            // Chance de sauter cette ligne (créer du vide)
            if (gap_dist(rng_)) {
                continue;
            }

            int interval_count = count_dist(rng_);
            interval_count = std::clamp(interval_count, 1, 4);

            generate_random_intervals_on_line(
                result, y,
                params.x_min, params.x_max,
                interval_count,
                params.min_interval_length,
                params.max_gap_length);
        }

        result.normalize();
        return result;
    }

    // =========================================================================
    // GÉNÉRATION DE CAS DE TEST SPÉCIFIQUES
    // =========================================================================

    /**
     * @brief Génère un mesh avec des intervalles adjacents (start == end précédent)
     */
    [[nodiscard]] Mesh2D create_adjacent_intervals() {
        return create_rectangle(0.0f, 100.0f, 0, 10);
    }

    /**
     * @brief Génère un mesh avec des intervalles qui se touchent sans se chevaucher
     */
    [[nodiscard]] Mesh2D create_touching_intervals() {
        Mesh2D result;
        for (y_coord_t y = 0; y <= 10; ++y) {
            result.add_interval(y, Interval{0.0f, 30.0f});
            result.add_interval(y, Interval{30.0f, 60.0f});
            result.add_interval(y, Interval{60.0f, 100.0f});
        }
        result.normalize();
        return result;
    }

    /**
     * @brief Génère un mesh avec un seul intervalle par ligne (cas simple)
     */
    [[nodiscard]] Mesh2D create_single_interval_per_line() {
        return create_rectangle(10.0f, 90.0f, 0, 50);
    }

    /**
     * @brief Génère un mesh avec 4 intervalles par ligne (cas max)
     */
    [[nodiscard]] Mesh2D create_four_intervals_per_line() {
        Mesh2D result;
        for (y_coord_t y = 0; y <= 20; ++y) {
            result.add_interval(y, Interval{0.0f, 20.0f});
            result.add_interval(y, Interval{25.0f, 45.0f});
            result.add_interval(y, Interval{55.0f, 75.0f});
            result.add_interval(y, Interval{80.0f, 100.0f});
        }
        result.normalize();
        return result;
    }

    /**
     * @brief Génère deux rectangles qui se chevauchent partiellement
     */
    [[nodiscard]] std::pair<Mesh2D, Mesh2D> create_overlapping_rectangles() {
        // Rectangle A: [0, 100] en X, [0, 20] en Y
        Mesh2D a = create_rectangle(0.0f, 100.0f, 0, 20);

        // Rectangle B: [50, 150] en X, [10, 30] en Y
        // Chevauchement: [50, 100] en X, [10, 20] en Y
        Mesh2D b = create_rectangle(50.0f, 150.0f, 10, 30);

        return {std::move(a), std::move(b)};
    }

    /**
     * @brief Génère deux rectangles disjoints (pas d'intersection)
     */
    [[nodiscard]] std::pair<Mesh2D, Mesh2D> create_disjoint_rectangles() {
        Mesh2D a = create_rectangle(0.0f, 50.0f, 0, 10);
        Mesh2D b = create_rectangle(100.0f, 150.0f, 20, 30);
        return {std::move(a), std::move(b)};
    }

    /**
     * @brief Génère deux rectangles où A est entièrement contenu dans B
     */
    [[nodiscard]] std::pair<Mesh2D, Mesh2D> create_contained_rectangles() {
        Mesh2D a = create_rectangle(25.0f, 75.0f, 5, 15);
        Mesh2D b = create_rectangle(0.0f, 100.0f, 0, 20);
        return {std::move(a), std::move(b)};
    }

private:
    std::mt19937 rng_;

    /**
     * @brief Génère des intervalles aléatoires sur une ligne Y spécifique
     */
    void generate_random_intervals_on_line(
        Mesh2D& mesh,
        y_coord_t y,
        coord_t x_min, coord_t x_max,
        int interval_count,
        float min_interval_length,
        float max_gap_length)
    {
        std::uniform_real_distribution<coord_t> length_dist(
            min_interval_length,
            (x_max - x_min) / interval_count - min_interval_length);

        std::uniform_real_distribution<coord_t> gap_dist(1.0f, max_gap_length);

        coord_t current_x = x_min;

        for (int i = 0; i < interval_count; ++i) {
            // Espace restant
            coord_t remaining = x_max - current_x;

            if (remaining <= min_interval_length) {
                // Plus assez de place, on arrête
                break;
            }

            // Longueur de l'intervalle (avec égard pour l'espace restant)
            coord_t max_len = remaining - min_interval_length;
            coord_t interval_len = std::min(
                length_dist(rng_),
                max_len);

            if (interval_len < min_interval_length) {
                break;
            }

            coord_t interval_end = current_x + interval_len;
            mesh.add_interval(y, Interval{current_x, interval_end});

            // Gap pour le prochain intervalle
            coord_t gap = std::min(gap_dist(rng_), remaining - interval_len);
            current_x = interval_end + gap;
        }
    }
};

} // namespace fast_intersection
