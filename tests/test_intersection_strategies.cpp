#include "fast_intersection/naive_intersection.hpp"
#include "fast_intersection/mesh_generator.hpp"
#include <gtest/gtest.h>

using namespace fast_intersection;

// ============================================================================
// TESTS STRATEGIES D'INTERSECTION
// ============================================================================

class IntersectionStrategyTest : public ::testing::Test {
protected:
    MeshGenerator gen_{42};
    NaiveIntersectionStrategy strategy_;
};

// ============================================================================
// CAS SIMPLES
// ============================================================================

TEST_F(IntersectionStrategyTest, EmptyAndEmpty) {
    Mesh2D empty_a;
    Mesh2D empty_b;

    auto result = strategy_.intersect(empty_a, empty_b);

    EXPECT_TRUE(result.is_empty());
    EXPECT_EQ(result.total_area(), 0.0);
}

TEST_F(IntersectionStrategyTest, EmptyAndNonEmpty) {
    Mesh2D empty;
    Mesh2D rect = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 10);

    auto result = strategy_.intersect(empty, rect);

    EXPECT_TRUE(result.is_empty());
}

TEST_F(IntersectionStrategyTest, NonEmptyAndEmpty) {
    Mesh2D rect = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 10);
    Mesh2D empty;

    auto result = strategy_.intersect(rect, empty);

    EXPECT_TRUE(result.is_empty());
}

TEST_F(IntersectionStrategyTest, IdenticalRectangles) {
    Mesh2D rect = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 9);  // 10 lignes (0-9)

    auto result = strategy_.intersect(rect, rect);

    EXPECT_EQ(result, rect);
    EXPECT_DOUBLE_EQ(result.total_area(), 1000.0);  // 100 * 10 = 1000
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

    EXPECT_DOUBLE_EQ(result.total_area(), 550.0);

    // Vérifier les bornes
    auto* intervals = result.get_intervals(10);
    ASSERT_NE(intervals, nullptr);
    ASSERT_EQ(intervals->size(), 1);
    EXPECT_FLOAT_EQ((*intervals)[0].start, 50.0f);
    EXPECT_FLOAT_EQ((*intervals)[0].end, 100.0f);

    // Y va de 10 à 20 (11 lignes)
    EXPECT_EQ(result.line_count(), 11);
}

TEST_F(IntersectionStrategyTest, DisjointRectangles) {
    auto [a, b] = gen_.create_disjoint_rectangles();

    auto result = strategy_.intersect(a, b);

    EXPECT_TRUE(result.is_empty());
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
    // Attendu: [25, 30] [30, 45] [55, 60] [60, 75]
    // Après normalisation: [25, 45] [55, 75]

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

    auto* intervals = result.get_intervals(0);
    ASSERT_NE(intervals, nullptr);
    ASSERT_EQ(intervals->size(), 2);

    EXPECT_FLOAT_EQ((*intervals)[0].start, 25.0f);
    EXPECT_FLOAT_EQ((*intervals)[0].end, 45.0f);

    EXPECT_FLOAT_EQ((*intervals)[1].start, 55.0f);
    EXPECT_FLOAT_EQ((*intervals)[1].end, 75.0f);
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

    auto result_ab = strategy_.intersect(a, b);
    auto result_ba = strategy_.intersect(b, a);

    EXPECT_EQ(result_ab, result_ba);
}

// ============================================================================
// RANDOM GEOMETRY
// ============================================================================

TEST_F(IntersectionStrategyTest, RandomGeometryCommutativity) {
    auto params = RandomGeometryParams::default_params();
    params.y_max = 20;  // Plus petit pour les tests

    auto a = gen_.create_random_geometry(params);
    params.seed = 123;  // Seed différent pour B
    auto b = gen_.create_random_geometry(params);

    auto result_ab = strategy_.intersect(a, b);
    auto result_ba = strategy_.intersect(b, a);

    EXPECT_EQ(result_ab, result_ba);
}

TEST_F(IntersectionStrategyTest, RandomGeometryResultSubset) {
    auto params = RandomGeometryParams::default_params();
    params.y_max = 20;

    auto a = gen_.create_random_geometry(params);
    params.seed = 123;  // Seed différent pour B
    auto b = gen_.create_random_geometry(params);

    auto result = strategy_.intersect(a, b);

    // L'intersection doit être un sous-ensemble de A
    double area_a = a.total_area();
    double area_result = result.total_area();
    EXPECT_LE(area_result, area_a);

    // L'intersection doit être un sous-ensemble de B
    double area_b = b.total_area();
    EXPECT_LE(area_result, area_b);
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
    auto params = RandomGeometryParams::default_params();
    params.y_max = 50;

    auto a = gen_.create_random_geometry(params);
    params.seed = 123;  // Seed différent pour B
    auto b = gen_.create_random_geometry(params);

    auto result = strategy_.intersect(a, b);

    EXPECT_TRUE(result.is_valid());
}
