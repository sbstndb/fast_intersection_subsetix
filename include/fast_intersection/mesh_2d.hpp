#pragma once

#include "types.hpp"
#include <vector>
#include <map>
#include <algorithm>
#include <cassert>
#include <cstdint>

namespace fast_intersection {

/**
 * @brief Représentation d'un Mesh 2D compressé par intervalles sur X
 *
 * Le mesh est stocké comme une map de Y vers une liste d'intervalles X.
 * Cette représentation est "sparse" : seules les lignes contenant des
 * intervalles sont stockées.
 *
 * Structure interne:
 *   std::map<y_coord_t, std::vector<Interval>>
 *
 * Contrainte de densité: 1 à 4 intervalles maximum par ligne Y.
 */
class Mesh2D {
public:
    // =========================================================================
    // TYPES
    // =========================================================================

    using IntervalList = std::vector<Interval>;
    using Storage = std::map<y_coord_t, IntervalList>;

    using iterator = Storage::iterator;
    using const_iterator = Storage::const_iterator;
    using size_type = Storage::size_type;

    // =========================================================================
    // CONSTRUCTEURS
    // =========================================================================

    Mesh2D() = default;

    // =========================================================================
    // ACCESSEURS
    // =========================================================================

    /// Retourne les intervalles pour une ligne Y donnée (ou nullptr si vide)
    [[nodiscard]] const IntervalList* get_intervals(y_coord_t y) const {
        auto it = intervals_.find(y);
        if (it != intervals_.end()) {
            return &it->second;
        }
        return nullptr;
    }

    /// Retourne les intervalles pour une ligne Y (crée la ligne si nécessaire)
    IntervalList& get_or_create(y_coord_t y) {
        return intervals_[y];
    }

    /// Ajoute un intervalle à une ligne Y
    void add_interval(y_coord_t y, Interval interval) {
        if (!interval.is_empty()) {
            intervals_[y].push_back(interval);
        }
    }

    /// Nombre de lignes Y contenant des intervalles
    [[nodiscard]] size_type line_count() const noexcept {
        return intervals_.size();
    }

    /// Retourne vrai si le mesh est vide
    [[nodiscard]] bool is_empty() const noexcept {
        return intervals_.empty();
    }

    /// Retourne toutes les lignes Y du mesh (triées)
    [[nodiscard]] std::vector<y_coord_t> get_ys() const {
        std::vector<y_coord_t> result;
        result.reserve(intervals_.size());
        for (const auto& [y, _] : intervals_) {
            result.push_back(y);
        }
        return result;
    }

    /// Retourne l'itérateur de début
    [[nodiscard]] const_iterator begin() const noexcept { return intervals_.begin(); }
    [[nodiscard]] iterator begin() noexcept { return intervals_.begin(); }

    /// Retourne l'itérateur de fin
    [[nodiscard]] const_iterator end() const noexcept { return intervals_.end(); }
    [[nodiscard]] iterator end() noexcept { return intervals_.end(); }

    // =========================================================================
    // OPERATIONS
    // =========================================================================

    /// Trie et fusionne les intervalles chevauchants sur chaque ligne Y
    void normalize() {
        for (auto& [y, intervals] : intervals_) {
            if (intervals.empty()) continue;

            // Trier par start
            std::sort(intervals.begin(), intervals.end(),
                [](const Interval& a, const Interval& b) {
                    return a.start < b.start;
                });

            // Fusionner les intervalles chevauchants/adjacents
            IntervalList merged;
            merged.reserve(intervals.size());

            Interval current = intervals[0];
            for (size_t i = 1; i < intervals.size(); ++i) {
                if (intervals[i].start <= current.end) {
                    // Chevauchement ou adjacent : fusionner
                    current.end = std::max(current.end, intervals[i].end);
                } else {
                    merged.push_back(current);
                    current = intervals[i];
                }
            }
            merged.push_back(current);

            intervals = std::move(merged);
        }

        // Supprimer les lignes vides
        for (auto it = intervals_.begin(); it != intervals_.end(); ) {
            if (it->second.empty()) {
                it = intervals_.erase(it);
            } else {
                ++it;
            }
        }
    }

    /// Calcule le nombre total d'intervalles dans le mesh
    [[nodiscard]] size_t total_interval_count() const {
        size_t count = 0;
        for (const auto& [_, intervals] : intervals_) {
            count += intervals.size();
        }
        return count;
    }

    /// Calcule l'aire totale du mesh (somme des longueurs des intervalles)
    [[nodiscard]] double total_area() const {
        double area = 0.0;
        for (const auto& [_, intervals] : intervals_) {
            for (const auto& iv : intervals) {
                area += static_cast<double>(iv.length());
            }
        }
        return area;
    }

    /// Vérifie l'intégrité du mesh (intervalles valides, triés, non-chevauchants)
    [[nodiscard]] bool is_valid() const {
        for (const auto& [y, intervals] : intervals_) {
            coord_t prev_end = -INF;
            for (const auto& iv : intervals) {
                if (iv.is_empty()) return false;
                if (iv.start < prev_end) return false;  // Non trié ou chevauchant
                prev_end = iv.end;
            }
        }
        return true;
    }

    /// Égalité structurale entre deux meshes
    [[nodiscard]] bool operator==(const Mesh2D& other) const {
        return intervals_ == other.intervals_;
    }

    [[nodiscard]] bool operator!=(const Mesh2D& other) const {
        return !(*this == other);
    }

    // =========================================================================
    // ACTIVE LINE LIST (pour optimisation)
    // =========================================================================

    /**
     * @brief Structure compacte pour itérer uniquement sur les lignes actives
     *
     * Utilisé pour construire la liste des lignes à traiter lors d'une
     * intersection entre deux meshes.
     */
    struct ActiveLine {
        y_coord_t y;
        const IntervalList* intervals_a;  // Peut être nullptr
        const IntervalList* intervals_b;  // Peut être nullptr

        ActiveLine() : y{}, intervals_a{}, intervals_b{} {}

        ActiveLine(y_coord_t y_, const IntervalList* a, const IntervalList* b)
            : y(y_), intervals_a(a), intervals_b(b) {}
    };

    /**
     * @brief Construit la liste des lignes actives pour l'intersection A ∩ B
     *
     * Cette liste contient toutes les lignes Y qui ont des données
     * dans A OU dans B.
     */
    [[nodiscard]] std::vector<ActiveLine> build_active_line_list(
        const Mesh2D& other) const
    {
        std::vector<ActiveLine> result;
        result.reserve(intervals_.size() + other.intervals_.size());

        auto it_a = intervals_.begin();
        auto it_b = other.intervals_.begin();
        const auto end_a = intervals_.end();
        const auto end_b = other.intervals_.end();

        // Fusion de deux maps triées
        while (it_a != end_a || it_b != end_b) {
            if (it_b == end_b || (it_a != end_a && it_a->first < it_b->first)) {
                // Ligne uniquement dans A
                result.emplace_back(it_a->first, &it_a->second, nullptr);
                ++it_a;
            } else if (it_a == end_a || it_b->first < it_a->first) {
                // Ligne uniquement dans B
                result.emplace_back(it_b->first, nullptr, &it_b->second);
                ++it_b;
            } else {
                // Ligne dans les deux
                result.emplace_back(it_a->first, &it_a->second, &it_b->second);
                ++it_a;
                ++it_b;
            }
        }

        return result;
    }

private:
    Storage intervals_;
};

} // namespace fast_intersection
