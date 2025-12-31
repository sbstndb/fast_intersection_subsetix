#pragma once

#include "mesh_2d.hpp"
#include <memory>

namespace fast_intersection {

/**
 * @brief Interface de base pour les stratégies d'intersection
 *
 * Toutes les stratégies doivent implémenter la méthode intersect()
 * qui prend deux meshes A et B et retourne leur intersection A ∩ B.
 */
class IIntersectionStrategy {
public:
    virtual ~IIntersectionStrategy() = default;

    /**
     * @brief Calcule l'intersection de deux meshes A ∩ B
     *
     * @param a Premier mesh
     * @param b Second mesh
     * @return Mesh2D résultat de l'intersection
     */
    [[nodiscard]] virtual Mesh2D intersect(const Mesh2D& a, const Mesh2D& b) const = 0;

    /**
     * @brief Retourne le nom de la stratégie (pour logging/benchmarks)
     */
    [[nodiscard]] virtual const char* name() const = 0;
};

/**
 * @brief Pointeur partagé sur une stratégie d'intersection
 */
using StrategyPtr = std::unique_ptr<IIntersectionStrategy>;

} // namespace fast_intersection
