#include "fast_intersection/mesh_2d.hpp"
#include "fast_intersection/mesh_generator.hpp"
#include <gtest/gtest.h>

using namespace fast_intersection;

// ============================================================================
// TESTS MESH2D - CONSTRUCTION ET ACCES
// ============================================================================

TEST(Mesh2DTest, DefaultConstruction) {
    Mesh2D mesh;
    EXPECT_TRUE(mesh.is_empty());
    EXPECT_EQ(mesh.line_count(), 0);
}

TEST(Mesh2DTest, AddInterval) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{10.0f, 20.0f});
    mesh.add_interval(0, Interval{30.0f, 40.0f});
    mesh.add_interval(5, Interval{15.0f, 25.0f});

    EXPECT_EQ(mesh.line_count(), 2);
    EXPECT_FALSE(mesh.is_empty());

    auto* intervals = mesh.get_intervals(0);
    ASSERT_NE(intervals, nullptr);
    EXPECT_EQ(intervals->size(), 2);

    intervals = mesh.get_intervals(5);
    ASSERT_NE(intervals, nullptr);
    EXPECT_EQ(intervals->size(), 1);

    EXPECT_EQ(mesh.get_intervals(999), nullptr);
}

TEST(Mesh2DTest, GetOrCreate) {
    Mesh2D mesh;
    auto& intervals = mesh.get_or_create(10);
    EXPECT_TRUE(intervals.empty());

    intervals.push_back(Interval{5.0f, 15.0f});

    auto* retrieved = mesh.get_intervals(10);
    ASSERT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved->size(), 1);
}

TEST(Mesh2DTest, GetYs) {
    Mesh2D mesh;
    mesh.add_interval(5, Interval{0.0f, 10.0f});
    mesh.add_interval(2, Interval{0.0f, 10.0f});
    mesh.add_interval(8, Interval{0.0f, 10.0f});

    auto ys = mesh.get_ys();
    EXPECT_EQ(ys.size(), 3);
    // La map trie les clés
    EXPECT_EQ(ys[0], 2);
    EXPECT_EQ(ys[1], 5);
    EXPECT_EQ(ys[2], 8);
}

// ============================================================================
// TESTS MESH2D - NORMALISATION
// ============================================================================

TEST(Mesh2DTest, NormalizeSortedAndMerged) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{30.0f, 40.0f});
    mesh.add_interval(0, Interval{10.0f, 20.0f});
    mesh.add_interval(0, Interval{15.0f, 25.0f});

    mesh.normalize();

    auto* intervals = mesh.get_intervals(0);
    ASSERT_NE(intervals, nullptr);
    ASSERT_EQ(intervals->size(), 2);

    EXPECT_FLOAT_EQ((*intervals)[0].start, 10.0f);
    EXPECT_FLOAT_EQ((*intervals)[0].end, 25.0f);

    EXPECT_FLOAT_EQ((*intervals)[1].start, 30.0f);
    EXPECT_FLOAT_EQ((*intervals)[1].end, 40.0f);
}

TEST(Mesh2DTest, NormalizeEmptyIntervalsRemoved) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{10.0f, 10.0f});  // Vide
    mesh.add_interval(1, Interval{10.0f, 20.0f});  // Valide

    mesh.normalize();

    EXPECT_EQ(mesh.get_intervals(0), nullptr);
    ASSERT_NE(mesh.get_intervals(1), nullptr);
    EXPECT_EQ(mesh.get_intervals(1)->size(), 1);
}

// ============================================================================
// TESTS MESH2D - VALIDITE
// ============================================================================

TEST(Mesh2DTest, IsValidTrue) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{10.0f, 20.0f});
    mesh.add_interval(0, Interval{30.0f, 40.0f});
    mesh.normalize();

    EXPECT_TRUE(mesh.is_valid());
}

TEST(Mesh2DTest, IsValidFalseUnsorted) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{30.0f, 40.0f});
    mesh.add_interval(0, Interval{10.0f, 20.0f});
    // Pas de normalize()

    EXPECT_FALSE(mesh.is_valid());
}

TEST(Mesh2DTest, IsValidFalseEmptyInterval) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{10.0f, 10.0f});  // Vide
    // add_interval ne rajoute PAS les intervalles vides
    // Donc le mesh reste vide, ce qui est valide
    EXPECT_TRUE(mesh.is_valid());
    EXPECT_EQ(mesh.line_count(), 0);
}

TEST(Mesh2DTest, IsValidFalseOverlapping) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{10.0f, 25.0f});
    mesh.add_interval(0, Interval{20.0f, 30.0f});  // Chevauchement

    EXPECT_FALSE(mesh.is_valid());
}

// ============================================================================
// TESTS MESH2D - METRIQUES
// ============================================================================

TEST(Mesh2DTest, TotalIntervalCount) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{10.0f, 20.0f});
    mesh.add_interval(0, Interval{30.0f, 40.0f});
    mesh.add_interval(1, Interval{5.0f, 15.0f});

    EXPECT_EQ(mesh.total_interval_count(), 3);
}

TEST(Mesh2DTest, TotalArea) {
    Mesh2D mesh;
    mesh.add_interval(0, Interval{0.0f, 10.0f});
    mesh.add_interval(0, Interval{20.0f, 30.0f});  // +10 de longueur
    mesh.add_interval(1, Interval{0.0f, 15.0f});   // +15 de longueur

    mesh.normalize();

    EXPECT_DOUBLE_EQ(mesh.total_area(), 35.0);
}

// ============================================================================
// TESTS MESH2D - ACTIVE LINE LIST
// ============================================================================

TEST(Mesh2DTest, BuildActiveLineList) {
    Mesh2D a;
    a.add_interval(0, Interval{0.0f, 10.0f});
    a.add_interval(2, Interval{0.0f, 10.0f});

    Mesh2D b;
    b.add_interval(1, Interval{0.0f, 10.0f});
    b.add_interval(2, Interval{0.0f, 10.0f});

    auto active_lines = a.build_active_line_list(b);

    ASSERT_EQ(active_lines.size(), 3);

    EXPECT_EQ(active_lines[0].y, 0);
    EXPECT_NE(active_lines[0].intervals_a, nullptr);
    EXPECT_EQ(active_lines[0].intervals_b, nullptr);

    EXPECT_EQ(active_lines[1].y, 1);
    EXPECT_EQ(active_lines[1].intervals_a, nullptr);
    EXPECT_NE(active_lines[1].intervals_b, nullptr);

    EXPECT_EQ(active_lines[2].y, 2);
    EXPECT_NE(active_lines[2].intervals_a, nullptr);
    EXPECT_NE(active_lines[2].intervals_b, nullptr);
}

// ============================================================================
// TESTS MESH2D - EQUALITE
// ============================================================================

TEST(Mesh2DTest, Equality) {
    Mesh2D a;
    a.add_interval(0, Interval{10.0f, 20.0f});
    a.add_interval(1, Interval{5.0f, 15.0f});
    a.normalize();

    Mesh2D b;
    b.add_interval(1, Interval{5.0f, 15.0f});
    b.add_interval(0, Interval{10.0f, 20.0f});
    b.normalize();

    EXPECT_EQ(a, b);
}

TEST(Mesh2DTest, Inequality) {
    Mesh2D a;
    a.add_interval(0, Interval{10.0f, 20.0f});
    a.normalize();

    Mesh2D b;
    b.add_interval(0, Interval{10.0f, 25.0f});
    b.normalize();

    EXPECT_NE(a, b);
}

// ============================================================================
// TESTS MESH2D - ITERATEURS
// ============================================================================

TEST(Mesh2DTest, Iterators) {
    Mesh2D mesh;
    mesh.add_interval(2, Interval{0.0f, 10.0f});
    mesh.add_interval(5, Interval{0.0f, 10.0f});
    mesh.add_interval(8, Interval{0.0f, 10.0f});

    std::vector<y_coord_t> visited;
    for (const auto& [y, intervals] : mesh) {
        visited.push_back(y);
    }

    ASSERT_EQ(visited.size(), 3);
    EXPECT_EQ(visited[0], 2);
    EXPECT_EQ(visited[1], 5);
    EXPECT_EQ(visited[2], 8);
}
