#include "test_common.hpp"
#include <gtest/gtest.h>

using namespace fast_intersection;
using namespace fit;

// ============================================================================
// TESTS DES PROPRIETES ALGEBRIQUES DE L'INTERSECTION
// ============================================================================

// Utilise le fixture générique avec la stratégie Naive
DECLARE_STRATEGY_TESTS(NaiveIntersectionStrategy, AlgebraicPropertiesTest);

// ============================================================================
// PROPRIETES FONDAMENTALES
// ============================================================================

TEST_F(AlgebraicPropertiesTest, Idempotence_A_Intersect_A_Equals_A) {
    // A ∩ A = A
    auto mesh = gen_.create_random_geometry(RandomGeometryParams::default_params());
    TEST_IDEMPOTENCE(strategy_, mesh);
}

TEST_F(AlgebraicPropertiesTest, Commutativity_A_Intersect_B_Equals_B_Intersect_A) {
    // A ∩ B = B ∩ A
    auto [a, b] = make_random_pair();
    TEST_COMMUTATIVITY(strategy_, a, b);
}

TEST_F(AlgebraicPropertiesTest, Associativity_A_Intersect_B_Intersect_C) {
    // (A ∩ B) ∩ C = A ∩ (B ∩ C)
    auto [a, b, c] = make_random_triplet(gen_, 30);
    TEST_ASSOCIATIVITY(strategy_, a, b, c);
}

TEST_F(AlgebraicPropertiesTest, IdentityElement_EmptySet) {
    // A ∩ ∅ = ∅
    auto mesh = gen_.create_random_geometry(RandomGeometryParams::default_params());
    TEST_IDENTITY_EMPTY(strategy_, mesh);
}

// ============================================================================
// PROPRIETES D'INCLUSION
// ============================================================================

TEST_F(AlgebraicPropertiesTest, IntersectionIsSubsetOfA) {
    // A ∩ B ⊆ A
    auto [a, b] = make_random_pair();
    TEST_SUBSET_OF_A(strategy_, a, b);
}

TEST_F(AlgebraicPropertiesTest, IntersectionIsSubsetOfB) {
    // A ∩ B ⊆ B
    auto [a, b] = make_random_pair();
    TEST_SUBSET_OF_B(strategy_, a, b);
}

TEST_F(AlgebraicPropertiesTest, Monotonicity) {
    // Si A ⊆ B, alors A ∩ C ⊆ B ∩ C
    auto [a, b] = gen_.create_contained_rectangles();  // a ⊆ b
    auto c = gen_.create_random_geometry(RandomGeometryParams::default_params());

    auto ac = strategy_.intersect(a, c);
    auto bc = strategy_.intersect(b, c);

    EXPECT_LE(ac.total_area(), bc.total_area());
}

// ============================================================================
// PROPRIETES AVEC INCLUSION
// ============================================================================

TEST_F(AlgebraicPropertiesTest, ContainedInBoth) {
    // Si A ⊆ B et A ⊆ C, alors A ⊆ (B ∩ C)
    auto [a, b] = gen_.create_contained_rectangles();  // a ⊆ b
    // Créer C tel que A ⊆ C aussi
    auto c = MeshGenerator::create_rectangle(
        static_cast<coord_t>(a.get_intervals(5)->front().start - 5),
        static_cast<coord_t>(a.get_intervals(5)->front().end + 5),
        0, 20);

    auto bc = strategy_.intersect(b, c);

    // L'intersection de A avec (B ∩ C) doit être A
    auto a_bc = strategy_.intersect(a, bc);
    EXPECT_EQ(a_bc, a);
}

// ============================================================================
// DISTRIBUTIVITE (par rapport à l'union - quand on l'aura)
// Note: Ces tests seront complétés quand on aura l'union
// ============================================================================

// A ∩ (B ∪ C) = (A ∩ B) ∪ (A ∩ C)
TEST_F(AlgebraicPropertiesTest, DistributivityOverUnion) {
    // TODO: Implémenter quand on aura l'union
    // Pour l'instant, on teste avec des cas où B ∪ C = B (C disjoint ou vide)

    // Si C est disjoint de B et de A:
    // A ∩ (B ∪ C) = A ∩ B (si C disjoint de A)
    auto a = MeshGenerator::create_rectangle(0.0f, 100.0f, 0, 9);   // 10 lignes
    auto b = MeshGenerator::create_rectangle(50.0f, 150.0f, 0, 9);  // 10 lignes
    auto c = MeshGenerator::create_rectangle(200.0f, 300.0f, 0, 9); // Disjoint

    auto ab = strategy_.intersect(a, b);
    // A ∩ B = [50, 100] en X, [0, 9] en Y (10 lignes)
    EXPECT_AREA(ab, 500.0);
}

// ============================================================================
// CAS LIMITES
// ============================================================================

TEST_F(AlgebraicPropertiesTest, SingleIntervalPerLine) {
    auto mesh = gen_.create_single_interval_per_line();
    TEST_IDEMPOTENCE(strategy_, mesh);
}

TEST_F(AlgebraicPropertiesTest, FourIntervalsPerLine) {
    auto mesh = gen_.create_four_intervals_per_line();
    TEST_IDEMPOTENCE(strategy_, mesh);
}

TEST_F(AlgebraicPropertiesTest, EmptyIntersection_AllDisjoint) {
    auto [a, b] = gen_.create_disjoint_rectangles();

    auto result = strategy_.intersect(a, b);

    EXPECT_EMPTY(result);
}

// ============================================================================
// CAS PARTICULIERS
// ============================================================================

TEST_F(AlgebraicPropertiesTest, AdjacentIntervals) {
    // Teste le cas où deux intervalles se touchent (start == end précédent)
    auto a = gen_.create_adjacent_intervals();
    auto b = gen_.create_adjacent_intervals();

    auto result = strategy_.intersect(a, b);

    EXPECT_EQ(result, a);
}

TEST_F(AlgebraicPropertiesTest, PartialOverlapSingleLine) {
    // Cas simple: une ligne Y, chevauchement partiel
    Mesh2D a;
    a.add_interval(0, Interval{0.0f, 50.0f});
    a.normalize();

    Mesh2D b;
    b.add_interval(0, Interval{25.0f, 75.0f});
    b.normalize();

    auto result = strategy_.intersect(a, b);

    EXPECT_INTERVAL(result, 0, 0, 25.0f, 50.0f);
}

TEST_F(AlgebraicPropertiesTest, MultipleOverlapsOnSingleLine) {
    // Une ligne Y, A a 3 intervalles, B a 2 intervalles
    Mesh2D a;
    a.add_interval(0, Interval{0.0f, 20.0f});
    a.add_interval(0, Interval{40.0f, 60.0f});
    a.add_interval(0, Interval{70.0f, 90.0f});
    a.normalize();

    Mesh2D b;
    b.add_interval(0, Interval{10.0f, 30.0f});
    b.add_interval(0, Interval{50.0f, 80.0f});
    b.normalize();

    auto result = strategy_.intersect(a, b);

    // Après intersection et normalisation:
    // [10, 20] (de [0, 20] ∩ [10, 30])
    // [50, 60] (de [40, 60] ∩ [50, 80])
    // [70, 80] (de [70, 90] ∩ [50, 80])
    EXPECT_INTERVAL_COUNT(result, 0, 3);
    EXPECT_INTERVAL(result, 0, 0, 10.0f, 20.0f);
    EXPECT_INTERVAL(result, 0, 1, 50.0f, 60.0f);
    EXPECT_INTERVAL(result, 0, 2, 70.0f, 80.0f);
}

// ============================================================================
// TESTS DE STRESS (petits)
// ============================================================================

TEST_F(AlgebraicPropertiesTest, IdempotenceMultipleRandomMeshes) {
    auto params = RandomGeometryParams::default_params();
    params.y_max = 30;

    for (int i = 0; i < 10; ++i) {
        params.seed = i * 123;
        auto mesh = gen_.create_random_geometry(params);

        auto result = strategy_.intersect(mesh, mesh);

        EXPECT_EQ(result, mesh) << "Seed: " << params.seed;
        EXPECT_TRUE(result.is_valid()) << "Seed: " << params.seed;
    }
}

TEST_F(AlgebraicPropertiesTest, CommutativityMultipleRandomMeshes) {
    auto params = RandomGeometryParams::default_params();
    params.y_max = 30;

    for (int i = 0; i < 10; ++i) {
        params.seed = i * 456;
        auto a = gen_.create_random_geometry(params);
        params.seed = i * 456 + 1;  // Seed différent pour B
        auto b = gen_.create_random_geometry(params);

        TEST_COMMUTATIVITY(strategy_, a, b);

        auto result_ab = strategy_.intersect(a, b);
        EXPECT_TRUE(result_ab.is_valid()) << "Seed: " << params.seed;
    }
}
