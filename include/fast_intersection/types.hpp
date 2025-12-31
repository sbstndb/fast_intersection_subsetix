#pragma once

#include <cstdint>
#include <limits>
#include <compare>

namespace fast_intersection {

/// ============================================================================
/// TYPES DE BASE
/// ============================================================================

using coord_t = float;
using y_coord_t = int32_t;

/// Constante pour représenter l'infini positif (pour sentinelles)
inline constexpr coord_t INF = std::numeric_limits<coord_t>::infinity();

/// ============================================================================
/// INTERVALLE 1D (sur l'axe X)
/// ============================================================================

/**
 * @brief Intervalle semi-ouvert [start, end[ sur l'axe X
 *
 * Note: On utilise semi-ouvert pour faciliter les calculs d'intersection
 *       et éviter les problèmes de bordures.
 */
struct Interval {
    coord_t start;  ///< Borne inférieure (incluse)
    coord_t end;    ///< Borne supérieure (exclue)

    /// Vérifie si l'intervalle est vide (start >= end)
    [[nodiscard]] constexpr bool is_empty() const noexcept {
        return start >= end;
    }

    /// Vérifie si un point est dans l'intervalle
    [[nodiscard]] constexpr bool contains(coord_t x) const noexcept {
        return x >= start && x < end;
    }

    /// Calcule la longueur de l'intervalle
    [[nodiscard]] constexpr coord_t length() const noexcept {
        return is_empty() ? coord_t{0} : (end - start);
    }

    /// Égalité structurale
    [[nodiscard]] constexpr bool operator==(const Interval&) const noexcept = default;
    [[nodiscard]] constexpr bool operator!=(const Interval&) const noexcept = default;
};

/// ============================================================================
/// INTERVALLES SUR UNE LIGNE Y
/// ============================================================================

/**
 * @brief Structure représentant une ligne Y avec ses intervalles X associés
 */
struct YLine {
    y_coord_t y;  ///< Coordonnée Y de la ligne

    /// Égalité (pour comparaison de lignes)
    [[nodiscard]] constexpr bool operator==(const YLine&) const noexcept = default;
    [[nodiscard]] constexpr bool operator!=(const YLine&) const noexcept = default;

    /// Comparaison pour tri (utilisé pour std::sort, std::map, etc.)
    [[nodiscard]] constexpr auto operator<=>(const YLine& other) const noexcept {
        return y <=> other.y;
    }
};

/// ============================================================================
/// EVENEMENT (pour sweep line)
/// ============================================================================

/**
 * @brief Événement de début ou de fin d'intervalle
 *
 * Utilisé pour les algorithmes de sweep line.
 * delta = +1 pour un début d'intervalle, -1 pour une fin
 */
struct Event {
    coord_t x;      ///< Position de l'événement
    int8_t delta;   ///< +1 (Start) ou -1 (End)

    [[nodiscard]] constexpr bool is_start() const noexcept { return delta > 0; }
    [[nodiscard]] constexpr bool is_end() const noexcept { return delta < 0; }

    /// Comparaison par position x (et delta pour stabilité)
    [[nodiscard]] constexpr std::partial_ordering operator<=>(const Event& other) const noexcept {
        if (x != other.x) return x <=> other.x;
        // Pour même x, comparer par delta : starts (+1) avant les ends (-1)
        return delta <=> other.delta;
    }
};

} // namespace fast_intersection
