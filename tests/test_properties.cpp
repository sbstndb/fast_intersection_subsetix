#include "fast_intersection/naive_intersection.hpp"
#include "fast_intersection/mesh_generator.hpp"
#include <gtest/gtest.h>

using namespace fast_intersection;

// ============================================================================
// TESTS DES PROPRIETES ALGEBRIQUES DE L'INTERSECTION
// ============================================================================

class AlgebraicPropertiesTest : public ::testing::Test {
protected:
    MeshGenerator gen_{42};
    NaiveIntersectionStrategy strategy_;
};

// ============================================================================
// PROPRIETES FONDAMENTALES
// ============================================================================

TEST_F(AlgebraicPropertiesTest, Idempotence_A_Intersect_A_Equals_A) {
    // A ∩ A = A
    auto mesh = gen_.create_random_geometry(RandomGeometryParams::default_params());

    auto result = strategy_.intersect(mesh, mesh);

    EXPECT_EQ(result, mesh);
}

TEST_F(AlgebraicPropertiesTest, Commutativity_A_Intersect_B_Equals_B_Intersect_A) {
    // A ∩ B = B ∩ A
    auto params = RandomGeometryParams::default_params();
    auto a = gen_.create_random_geometry(params);
    params.seed = 123;  // Seed différent pour B
    auto b = gen_.create_random_geometry(params);

    auto result_ab = strategy_.intersect(a, b);
    auto result_ba = strategy_.intersect(b, a);

    EXPECT_EQ(result_ab, result_ba);
}

TEST_F(AlgebraicPropertiesTest, Associativity_A_Intersect_B_Intersect_C) {
    // (A ∩ B) ∩ C = A ∩ (B ∩ C)
    auto params = RandomGeometryParams::default_params();
    params.y_max = 30;  // Plus petit pour les tests

    auto a = gen_.create_random_geometry(params);
    params.seed = 123;
    auto b = gen_.create_random_geometry(params);
    params.seed = 456;
    auto c = gen_.create_random_geometry(params);

    auto ab = strategy_.intersect(a, b);
    auto result_left = strategy_.intersect(ab, c);

    auto bc = strategy_.intersect(b, c);
    auto result_right = strategy_.intersect(a, bc);

    EXPECT_EQ(result_left, result_right);
}

TEST_F(AlgebraicPropertiesTest, IdentityElement_EmptySet) {
    // A ∩ ∅ = ∅
    auto mesh = gen_.create_random_geometry(RandomGeometryParams::default_params());
    Mesh2D empty;

    auto result = strategy_.intersect(mesh, empty);

    EXPECT_TRUE(result.is_empty());
}

// ============================================================================
// PROPRIETES D'INCLUSION
// ============================================================================

TEST_F(AlgebraicPropertiesTest, IntersectionIsSubsetOfA) {
    // A ∩ B ⊆ A
    auto params = RandomGeometryParams::default_params();
    auto a = gen_.create_random_geometry(params);
    params.seed = 123;  // Seed différent pour B
    auto b = gen_.create_random_geometry(params);

    auto result = strategy_.intersect(a, b);

    // L'aire de l'intersection doit être <= l'aire de A
    EXPECT_LE(result.total_area(), a.total_area());
}

TEST_F(AlgebraicPropertiesTest, IntersectionIsSubsetOfB) {
    // A ∩ B ⊆ B
    auto params = RandomGeometryParams::default_params();
    auto a = gen_.create_random_geometry(params);
    params.seed = 123;  // Seed différent pour B
    auto b = gen_.create_random_geometry(params);

    auto result = strategy_.intersect(a, b);

    // L'aire de l'intersection doit être <= l'aire de B
    EXPECT_LE(result.total_area(), b.total_area());
}

TEST_F(AlgebraicPropertiesTest, Monotonicity) {
    // Si A ⊆ B, alors A ∩ C ⊆ B ∩ C
    // On teste avec A contenu dans B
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
    EXPECT_DOUBLE_EQ(ab.total_area(), 500.0);
}

// ============================================================================
// CAS LIMITES
// ============================================================================

TEST_F(AlgebraicPropertiesTest, SingleIntervalPerLine) {
    auto mesh = gen_.create_single_interval_per_line();

    auto result = strategy_.intersect(mesh, mesh);

    EXPECT_EQ(result, mesh);
}

TEST_F(AlgebraicPropertiesTest, FourIntervalsPerLine) {
    auto mesh = gen_.create_four_intervals_per_line();

    auto result = strategy_.intersect(mesh, mesh);

    EXPECT_EQ(result, mesh);
}

TEST_F(AlgebraicPropertiesTest, EmptyIntersection_AllDisjoint) {
    auto [a, b] = gen_.create_disjoint_rectangles();

    auto result = strategy_.intersect(a, b);

    EXPECT_TRUE(result.is_empty());
    EXPECT_DOUBLE_EQ(result.total_area(), 0.0);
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

    auto* intervals = result.get_intervals(0);
    ASSERT_NE(intervals, nullptr);
    ASSERT_EQ(intervals->size(), 1);
    EXPECT_FLOAT_EQ((*intervals)[0].start, 25.0f);
    EXPECT_FLOAT_EQ((*intervals)[0].end, 50.0f);
}

TEST_F(AlgebraicPropertiesTest, MultipleOverlapsOnSingleLine) {
    // Une ligne Y, A a 3 intervalles, B a 2 intervalles
    Mesh2D a;
    a.add_interval(0, Interval{0.0f, 20.0f});
    a.add_interval(0, Interval{40.0f, 60.0f});
    a.add_interval(0, Interval{70.0f, 90.0f});  // Changé pour être adjacent à [40, 60]
    a.normalize();

    Mesh2D b;
    b.add_interval(0, Interval{10.0f, 30.0f});   // Chevauche [0, 20] sur [10, 20]
    b.add_interval(0, Interval{50.0f, 80.0f});   // Chevauche [40, 60] et touche [70, 90]
    b.normalize();

    auto result = strategy_.intersect(a, b);

    // Après intersection et normalisation :
    // [10, 20] (de [0, 20] ∩ [10, 30])
    // [50, 60] et [70, 70] vide? Non, [70, 80] (de [70, 90] ∩ [50, 80])
    // Après fusion : [50, 60] [70, 80] (pas adjacents, donc 2 intervalles distincts)
    // Ou alors [50, 80] si [60, 70] est couvert par B...

    // En fait, l'intersection correcte est :
    // [0, 20] ∩ [10, 30] = [10, 20]
    // [40, 60] ∩ [50, 80] = [50, 60]
    // [70, 90] ∩ [50, 80] = [70, 80]
    // Total : 3 intervalles non adjacents

    auto* intervals = result.get_intervals(0);
    ASSERT_NE(intervals, nullptr);
    ASSERT_EQ(intervals->size(), 3);

    // [10, 20]
    EXPECT_FLOAT_EQ((*intervals)[0].start, 10.0f);
    EXPECT_FLOAT_EQ((*intervals)[0].end, 20.0f);

    // [50, 60]
    EXPECT_FLOAT_EQ((*intervals)[1].start, 50.0f);
    EXPECT_FLOAT_EQ((*intervals)[1].end, 60.0f);

    // [70, 80]
    EXPECT_FLOAT_EQ((*intervals)[2].start, 70.0f);
    EXPECT_FLOAT_EQ((*intervals)[2].end, 80.0f);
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

        auto result_ab = strategy_.intersect(a, b);
        auto result_ba = strategy_.intersect(b, a);

        EXPECT_EQ(result_ab, result_ba) << "Seed: " << params.seed;
        EXPECT_TRUE(result_ab.is_valid()) << "Seed: " << params.seed;
    }
}
