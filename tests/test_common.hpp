#pragma once

#include "fast_intersection/intersection_strategy.hpp"
#include "fast_intersection/mesh_2d.hpp"
#include "fast_intersection/mesh_generator.hpp"
#include "fast_intersection/naive_intersection.hpp"
#include <concepts>
#include <gtest/gtest.h>
#include <utility>

namespace fast_intersection::test_common {

/**
 * @brief Concept pour une stratégie d'intersection
 */
template<typename T>
concept IntersectionStrategy = requires(T strategy, const Mesh2D& a, const Mesh2D& b) {
    { strategy.intersect(a, b) } -> std::same_as<Mesh2D>;
    { strategy.name() } -> std::convertible_to<const char*>;
};

/**
 * @brief Fixture de test générique pour toute stratégie d'intersection
 *
 * Cette fixture utilise un template pour fonctionner avec N'IMPORTE QUELLE
 * stratégie d'intersection. Il suffit de l'instancier avec le type de stratégie.
 *
 * @tparam Strategy Le type de stratégie à tester (défaut: NaiveIntersectionStrategy)
 */
template<IntersectionStrategy Strategy = NaiveIntersectionStrategy>
class StrategyTest : public ::testing::Test {
protected:
    MeshGenerator gen_{42};
    Strategy strategy_;

    /**
     * @brief Crée une paire de géométries aléatoires
     *
     * @param seed_a Seed pour le premier mesh
     * @param seed_b Seed pour le second mesh
     * @return std::pair<Mesh2D, Mesh2D> Paire (A, B)
     */
    [[nodiscard]] std::pair<Mesh2D, Mesh2D> make_random_pair(
        uint32_t seed_a = 42,
        uint32_t seed_b = 123
    ) {
        auto params = RandomGeometryParams::default_params();
        params.seed = seed_a;
        auto a = gen_.create_random_geometry(params);
        params.seed = seed_b;
        auto b = gen_.create_random_geometry(params);
        return {std::move(a), std::move(b)};
    }

    /**
     * @brief Crée une paire de géométries aléatoires avec une taille donnée
     *
     * @param y_max Nombre de lignes Y
     * @param seed_a Seed pour le premier mesh
     * @param seed_b Seed pour le second mesh
     * @return std::pair<Mesh2D, Mesh2D> Paire (A, B)
     */
    [[nodiscard]] std::pair<Mesh2D, Mesh2D> make_random_pair(
        int y_max,
        uint32_t seed_a = 42,
        uint32_t seed_b = 123
    ) {
        auto params = RandomGeometryParams::default_params();
        params.y_max = y_max;
        params.seed = seed_a;
        auto a = gen_.create_random_geometry(params);
        params.seed = seed_b;
        auto b = gen_.create_random_geometry(params);
        return {std::move(a), std::move(b)};
    }

    /**
     * @brief Crée une paire de géométries aléatoires avec paramètres personnalisés
     *
     * @param params Paramètres de base (sera modifié avec seeds)
     * @param seed_a Seed pour le premier mesh
     * @param seed_b Seed pour le second mesh
     * @return std::pair<Mesh2D, Mesh2D> Paire (A, B)
     */
    [[nodiscard]] std::pair<Mesh2D, Mesh2D> make_random_pair(
        const RandomGeometryParams& params,
        uint32_t seed_a = 42,
        uint32_t seed_b = 123
    ) {
        auto a = gen_.create_random_geometry(params);
        auto modified_params = params;
        modified_params.seed = seed_b;
        auto b = gen_.create_random_geometry(modified_params);
        return {std::move(a), std::move(b)};
    }
};

} // namespace fast_intersection::test_common

// ============================================================================
// MACROS D'ASSERTION PERSONNALISÉES
// ============================================================================
// Ces macros simplifient les patterns d'assertion répétitifs
// ============================================================================

/**
 * @brief Vérifie qu'un intervalle existe à une position donnée
 */
#define EXPECT_INTERVAL(mesh, y, index, start_val, end_val) \
    do { \
        auto* ivs = (mesh).get_intervals(y); \
        ASSERT_NE(ivs, nullptr) << "No intervals found at Y=" << y; \
        ASSERT_GT(ivs->size(), index) << "Expected at least " << (index + 1) << " intervals at Y=" << y; \
        EXPECT_FLOAT_EQ((*ivs)[index].start, start_val) << "Interval " << index << " at Y=" << y; \
        EXPECT_FLOAT_EQ((*ivs)[index].end, end_val) << "Interval " << index << " at Y=" << y; \
    } while(0)

/**
 * @brief Vérifie le nombre d'intervalles à une position Y donnée
 */
#define EXPECT_INTERVAL_COUNT(mesh, y, count) \
    do { \
        auto* ivs = (mesh).get_intervals(y); \
        if (count == 0) { \
            EXPECT_EQ(ivs, nullptr) << "Expected no intervals at Y=" << y; \
        } else { \
            ASSERT_NE(ivs, nullptr) << "Expected intervals at Y=" << y; \
            EXPECT_EQ(ivs->size(), count) << "Interval count mismatch at Y=" << y; \
        } \
    } while(0)

/**
 * @brief Vérifie qu'un mesh est vide
 */
#define EXPECT_EMPTY(mesh) \
    do { \
        EXPECT_TRUE((mesh).is_empty()) << "Expected mesh to be empty"; \
        EXPECT_DOUBLE_EQ((mesh).total_area(), 0.0) << "Expected empty mesh to have zero area"; \
    } while(0)

/**
 * @brief Vérifie l'aire totale d'un mesh
 */
#define EXPECT_AREA(mesh, expected_area) \
    EXPECT_DOUBLE_EQ((mesh).total_area(), expected_area)

/**
 * @brief Vérifie que deux meshes sont égaux (y compris l'aire)
 */
#define EXPECT_MESH_EQ(actual, expected) \
    do { \
        EXPECT_EQ(actual, expected) << "Meshes are not equal"; \
        EXPECT_DOUBLE_EQ((actual).total_area(), (expected).total_area()) << "Areas differ"; \
    } while(0)

// ============================================================================
// MACROS DE TESTS DE PROPRIÉTÉS ALGÉBRIQUES
// ============================================================================
// Ces macros encapsulent les tests de propriétés algébriques courants
// ============================================================================

/**
 * @brief Teste la commutativité: A ∩ B = B ∩ A
 *
 * Utilisation:
 *   TEST_COMMUTATIVITY(strategy, a, b);
 */
#define TEST_COMMUTATIVITY(strategy, a, b) \
    do { \
        auto result_ab = (strategy).intersect(a, b); \
        auto result_ba = (strategy).intersect(b, a); \
        EXPECT_EQ(result_ab, result_ba) << "Commutativity failed: A∩B ≠ B∩A"; \
    } while(0)

/**
 * @brief Teste l'idempotence: A ∩ A = A
 *
 * Utilisation:
 *   TEST_IDEMPOTENCE(strategy, mesh);
 */
#define TEST_IDEMPOTENCE(strategy, mesh) \
    do { \
        auto result = (strategy).intersect(mesh, mesh); \
        EXPECT_EQ(result, mesh) << "Idempotence failed: A∩A ≠ A"; \
    } while(0)

/**
 * @brief Teste l'élément d'identité: A ∩ ∅ = ∅
 *
 * Utilisation:
 *   TEST_IDENTITY_EMPTY(strategy, mesh);
 */
#define TEST_IDENTITY_EMPTY(strategy, mesh) \
    do { \
        Mesh2D empty; \
        auto result = (strategy).intersect(mesh, empty); \
        EXPECT_TRUE(result.is_empty()) << "Identity with empty failed: A∩∅ ≠ ∅"; \
    } while(0)

/**
 * @brief Teste la propriété d'inclusion: A ∩ B ⊆ A
 *
 * Utilisation:
 *   TEST_SUBSET_OF_A(strategy, a, b);
 */
#define TEST_SUBSET_OF_A(strategy, a, b) \
    do { \
        auto result = (strategy).intersect(a, b); \
        EXPECT_LE(result.total_area(), a.total_area()) << "A∩B should be subset of A"; \
    } while(0)

/**
 * @brief Teste la propriété d'inclusion: A ∩ B ⊆ B
 *
 * Utilisation:
 *   TEST_SUBSET_OF_B(strategy, a, b);
 */
#define TEST_SUBSET_OF_B(strategy, a, b) \
    do { \
        auto result = (strategy).intersect(a, b); \
        EXPECT_LE(result.total_area(), b.total_area()) << "A∩B should be subset of B"; \
    } while(0)

/**
 * @brief Teste l'associativité: (A ∩ B) ∩ C = A ∩ (B ∩ C)
 *
 * Utilisation:
 *   TEST_ASSOCIATIVITY(strategy, a, b, c);
 */
#define TEST_ASSOCIATIVITY(strategy, a, b, c) \
    do { \
        auto ab = (strategy).intersect(a, b); \
        auto result_left = (strategy).intersect(ab, c); \
        auto bc = (strategy).intersect(b, c); \
        auto result_right = (strategy).intersect(a, bc); \
        EXPECT_EQ(result_left, result_right) << "Associativity failed: (A∩B)∩C ≠ A∩(B∩C)"; \
    } while(0)

// ============================================================================
// MACROS D'ENREGISTREMENT DE TESTS SIMPLIFIÉS
// ============================================================================
// Permet d'enregistrer rapidement des tests pour une nouvelle stratégie
// ============================================================================

/**
 * @brief Déclare les types de base pour les tests de stratégie
 *
 * Utilisation dans un fichier .cpp:
 *   DECLARE_STRATEGY_TESTS(MyIntersectionStrategy, MyStrategyTest);
 */
#define DECLARE_STRATEGY_TESTS(StrategyType, TestFixtureName) \
    using TestFixtureName = fast_intersection::test_common::StrategyTest<StrategyType>; \
    using TestFixtureName##Base = fast_intersection::test_common::StrategyTest<StrategyType>

// ============================================================================
// HELPERS SUPPLÉMENTAIRES
// ============================================================================

namespace fast_intersection::test_common {

/**
 * @brief Crée un ensemble de 3 géométries aléatoires pour tester l'associativité
 */
template<IntersectionStrategy S = NaiveIntersectionStrategy>
[[nodiscard]] std::tuple<Mesh2D, Mesh2D, Mesh2D> make_random_triplet(
    MeshGenerator& gen,
    int y_max = 30,
    uint32_t seed_a = 42,
    uint32_t seed_b = 123,
    uint32_t seed_c = 456
) {
    auto params = RandomGeometryParams::default_params();
    params.y_max = y_max;
    params.seed = seed_a;

    auto a = gen.create_random_geometry(params);
    params.seed = seed_b;
    auto b = gen.create_random_geometry(params);
    params.seed = seed_c;
    auto c = gen.create_random_geometry(params);

    return {std::move(a), std::move(b), std::move(c)};
}

} // namespace fast_intersection::test_common

namespace fi = fast_intersection;
namespace fit = fast_intersection::test_common;
