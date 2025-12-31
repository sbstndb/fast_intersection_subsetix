#pragma once

#include "intersection_strategy.hpp"
#include <vector>
#include <algorithm>

namespace fast_intersection {

/**
 * @brief Stratégie d'intersection NAÏVE
 *
 * Approche :
 * 1. Construire la liste des lignes actives (Y présentes dans A OU B)
 * 2. Pour chaque ligne Y commune aux deux meshes :
 *    - Parcourir tous les intervalles de A
 *    - Pour chaque intervalle de A, tester tous les intervalles de B
 *    - Si intersection existe, l'ajouter au résultat
 *
 * Complexité : O(L × I_A × I_B) où L est le nombre de lignes,
 *                               I_A et I_B le nombre d'intervalles par ligne
 *
 * Cette approche est simple mais pas optimale. Cependant, avec la contrainte
 * de 1-4 intervalles par ligne, elle reste acceptable pour les tests.
 */
class NaiveIntersectionStrategy : public IIntersectionStrategy {
public:
    /**
     * @brief Calcule A ∩ B avec l'approche naïve
     */
    [[nodiscard]] Mesh2D intersect(const Mesh2D& a, const Mesh2D& b) const override {
        Mesh2D result;

        // 1. Construire la liste des lignes actives
        auto active_lines = a.build_active_line_list(b);

        // 2. Traiter chaque ligne indépendamment
        for (const auto& active : active_lines) {
            // On ne traite que les lignes présentes dans les deux meshes
            if (active.intervals_a != nullptr && active.intervals_b != nullptr) {
                intersect_line(
                    active.y,
                    *active.intervals_a,
                    *active.intervals_b,
                    result);
            }
        }

        result.normalize();
        return result;
    }

    [[nodiscard]] const char* name() const override {
        return "Naive";
    }

private:
    /**
     * @brief Intersection de deux listes d'intervalles sur une même ligne Y
     *
     * Approche naïve : double boucle O(n × m)
     */
    void intersect_line(
        y_coord_t y,
        const Mesh2D::IntervalList& list_a,
        const Mesh2D::IntervalList& list_b,
        Mesh2D& result) const
    {
        // Double boucle : pour chaque intervalle de A, tester tous les intervalles de B
        for (const Interval& iv_a : list_a) {
            for (const Interval& iv_b : list_b) {
                Interval intersection = intersect_interval(iv_a, iv_b);
                if (!intersection.is_empty()) {
                    result.add_interval(y, intersection);
                }
            }
        }
    }

    /**
     * @brief Calcule l'intersection de deux intervalles 1D
     *
     * L'intersection de [a1, a2[ et [b1, b2[ est :
     *   [max(a1, b1), min(a2, b2)[
     *
     * Retourne un intervalle vide si pas d'intersection.
     */
    [[nodiscard]] static Interval intersect_interval(const Interval& a, const Interval& b) {
        Interval result;
        result.start = std::max(a.start, b.start);
        result.end = std::min(a.end, b.end);
        return result;  // Sera vide si start >= end
    }
};

} // namespace fast_intersection
