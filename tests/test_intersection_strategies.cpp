#include "test_common.hpp"
#include <gtest/gtest.h>

using namespace fast_intersection;
using namespace fit;

// ============================================================================
// TESTS STRATEGIES D'INTERSECTION
// ============================================================================

// Utilise le fixture générique avec la stratégie Naive
DECLARE_STRATEGY_TESTS(NaiveIntersectionStrategy, IntersectionStrategyTest);

// ============================================================================
// CAS SIMPLES
// ============================================================================

TEST_F(IntersectionStrategyTest, EmptyAndEmpty) {
    Mesh2D empty_a;
    Mesh2D empty_b;

    auto result = strategy_.intersect(empty_a, empty_b);

    EXPECT_EMPTY(result);
}

TEST_F(IntersectionStrategyTest, EmptyAndNonEmpty) {
    Mesh2D empty;
    Mesh2D rect = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 10);

    auto result = strategy_.intersect(empty, rect);

    EXPECT_EMPTY(result);
}

TEST_F(IntersectionStrategyTest, NonEmptyAndEmpty) {
    Mesh2D rect = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 10);
    Mesh2D empty;

    auto result = strategy_.intersect(rect, empty);

    EXPECT_EMPTY(result);
}

TEST_F(IntersectionStrategyTest, IdenticalRectangles) {
    Mesh2D rect = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 9);  // 10 lignes (0-9)

    auto result = strategy_.intersect(rect, rect);

    EXPECT_MESH_EQ(result, rect);
    EXPECT_AREA(result, 1000.0);  // 100 * 10 = 1000
}

// ============================================================================
// CAS DE CHEVAUCHEMENT
// ============================================================================

TEST_F(IntersectionStrategyTest, OverlappingRectangles) {
    auto [a, b] = gen_.create_overlapping_rectangles();

    // A: [0, 100] en X, [0, 20] en Y (21 lignes)
    // B: [50, 150] en X, [10, 30] en Y (21 lignes)
    // Chevauchement: [50, 100] en X, [10, 20] en Y (11 lignes)
    // Aire = 50 * 11 = 550

    auto result = strategy_.intersect(a, b);

    EXPECT_AREA(result, 550.0);

    // Vérifier les bornes avec macro personnalisée
    EXPECT_INTERVAL(result, 10, 0, 50.0f, 100.0f);

    // Y va de 10 à 20 (11 lignes)
    EXPECT_EQ(result.line_count(), 11);
}

TEST_F(IntersectionStrategyTest, DisjointRectangles) {
    auto [a, b] = gen_.create_disjoint_rectangles();

    auto result = strategy_.intersect(a, b);

    EXPECT_EMPTY(result);
}

TEST_F(IntersectionStrategyTest, ContainedRectangles) {
    auto [small, big] = gen_.create_contained_rectangles();

    // small est entièrement contenu dans big
    auto result = strategy_.intersect(small, big);

    EXPECT_EQ(result, small);
}

// ============================================================================
// CAS MULTIPLES INTERVALLES PAR LIGNE
// ============================================================================

TEST_F(IntersectionStrategyTest, TouchingIntervalsIntersection) {
    // A: [0, 30] [30, 60] [60, 100]
    // B: [25, 45] [55, 75]
    // Attendu: [25, 45] [55, 75]

    Mesh2D a;
    a.add_interval(0, Interval{0.0f, 30.0f});
    a.add_interval(0, Interval{30.0f, 60.0f});
    a.add_interval(0, Interval{60.0f, 100.0f});
    a.normalize();

    Mesh2D b;
    b.add_interval(0, Interval{25.0f, 45.0f});
    b.add_interval(0, Interval{55.0f, 75.0f});
    b.normalize();

    auto result = strategy_.intersect(a, b);

    EXPECT_INTERVAL(result, 0, 0, 25.0f, 45.0f);
    EXPECT_INTERVAL(result, 0, 1, 55.0f, 75.0f);
}

TEST_F(IntersectionStrategyTest, FourIntervalsPerLine) {
    auto a = gen_.create_four_intervals_per_line();
    auto b = gen_.create_four_intervals_per_line();

    auto result = strategy_.intersect(a, b);

    // Les deux meshes sont identiques, l'intersection est le mesh lui-même
    EXPECT_EQ(result, a);
}

// ============================================================================
// COMMUTATIVITE
// ============================================================================

TEST_F(IntersectionStrategyTest, Commutativity) {
    auto [a, b] = gen_.create_overlapping_rectangles();
    TEST_COMMUTATIVITY(strategy_, a, b);
}

// ============================================================================
// RANDOM GEOMETRY
// ============================================================================

TEST_F(IntersectionStrategyTest, RandomGeometryCommutativity) {
    auto [a, b] = make_random_pair(20);
    TEST_COMMUTATIVITY(strategy_, a, b);
}

TEST_F(IntersectionStrategyTest, RandomGeometryResultSubset) {
    auto [a, b] = make_random_pair(20);
    auto result = strategy_.intersect(a, b);

    // L'intersection doit être un sous-ensemble de A et de B
    TEST_SUBSET_OF_A(strategy_, a, b);
    TEST_SUBSET_OF_B(strategy_, a, b);
}

// ============================================================================
// VALIDITE DU RESULTAT
// ============================================================================

TEST_F(IntersectionStrategyTest, ResultIsValid) {
    auto [a, b] = gen_.create_overlapping_rectangles();

    auto result = strategy_.intersect(a, b);

    EXPECT_TRUE(result.is_valid());
}

TEST_F(IntersectionStrategyTest, RandomGeometryResultIsValid) {
    auto [a, b] = make_random_pair(50);

    auto result = strategy_.intersect(a, b);

    EXPECT_TRUE(result.is_valid());
}
