#include "fast_intersection/types.hpp"
#include <gtest/gtest.h>

using namespace fast_intersection;

// ============================================================================
// TESTS INTERVAL
// ============================================================================

TEST(IntervalTest, DefaultConstruction) {
    Interval iv{};
    // Un intervalle non-initialisé est considéré comme vide ou invalide
    // mais on ne teste pas cela ici car c'est un comportement indéfini
    (void)iv;  // Supprimer le warning unused variable
}

TEST(IntervalTest, IsEmpty) {
    Interval iv1{10.0f, 20.0f};
    EXPECT_FALSE(iv1.is_empty());

    Interval iv2{10.0f, 10.0f};
    EXPECT_TRUE(iv2.is_empty());

    Interval iv3{20.0f, 10.0f};
    EXPECT_TRUE(iv3.is_empty());
}

TEST(IntervalTest, Contains) {
    Interval iv{10.0f, 20.0f};

    EXPECT_TRUE(iv.contains(10.0f));
    EXPECT_TRUE(iv.contains(15.0f));
    EXPECT_FALSE(iv.contains(20.0f));  // Exclu (semi-ouvert)
    EXPECT_FALSE(iv.contains(5.0f));
    EXPECT_FALSE(iv.contains(25.0f));
}

TEST(IntervalTest, Length) {
    Interval iv1{10.0f, 20.0f};
    EXPECT_FLOAT_EQ(iv1.length(), 10.0f);

    Interval iv2{0.0f, 5.5f};
    EXPECT_FLOAT_EQ(iv2.length(), 5.5f);

    Interval iv3{10.0f, 10.0f};
    EXPECT_FLOAT_EQ(iv3.length(), 0.0f);
}

TEST(IntervalTest, Equality) {
    Interval iv1{10.0f, 20.0f};
    Interval iv2{10.0f, 20.0f};
    Interval iv3{10.0f, 25.0f};

    EXPECT_EQ(iv1, iv2);
    EXPECT_NE(iv1, iv3);
}

// ============================================================================
// TESTS YLINE
// ============================================================================

TEST(YLineTest, Comparison) {
    YLine line1{10};
    YLine line2{20};
    YLine line3{10};

    EXPECT_LT(line1, line2);
    EXPECT_GT(line2, line1);
    EXPECT_EQ(line1, line3);
}

// ============================================================================
// TESTS EVENT
// ============================================================================

TEST(EventTest, IsStartIsEnd) {
    Event start{10.0f, 1};
    Event end{20.0f, -1};

    EXPECT_TRUE(start.is_start());
    EXPECT_FALSE(start.is_end());

    EXPECT_FALSE(end.is_start());
    EXPECT_TRUE(end.is_end());
}

TEST(EventTest, Comparison) {
    Event e1{10.0f, 1};
    Event e2{10.0f, -1};
    Event e3{20.0f, 1};

    // Même x : comparaison par delta
    // e1 (delta=+1, start) vs e2 (delta=-1, end)
    // +1 > -1 numériquement, donc le résultat est greater
    auto cmp12 = e1 <=> e2;
    EXPECT_EQ(cmp12, std::partial_ordering::greater);

    // x différent : comparaison par x
    auto cmp13 = e1 <=> e3;
    EXPECT_EQ(cmp13, std::partial_ordering::less);

    auto cmp23 = e2 <=> e3;
    EXPECT_EQ(cmp23, std::partial_ordering::less);
}
