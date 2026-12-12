#include "dice.h"

#include <gtest/gtest.h>

#include <array>
#include <string>

namespace {

void expect_group(const DiceGroup& group, int count, int sides, int modifier) {
    EXPECT_EQ(group.count, count);
    EXPECT_EQ(group.sides, sides);
    EXPECT_EQ(group.modifier, modifier);
}

}

TEST(Parse, ExampleFromTask) {
    DiceSpec spec;
    ASSERT_TRUE(parse_dice("2d6+2,3d10", spec));
    ASSERT_EQ(spec.groups.size(), 2u);
    expect_group(spec.groups[0], 2, 6, 2);
    expect_group(spec.groups[1], 3, 10, 0);
    EXPECT_EQ(spec_to_string(spec), "2d6+2,3d10");
}

TEST(Parse, ShortFormsAndSpaces) {
    DiceSpec spec;
    ASSERT_TRUE(parse_dice("d6", spec));
    expect_group(spec.groups[0], 1, 6, 0);
    EXPECT_EQ(spec_to_string(spec), "1d6");

    ASSERT_TRUE(parse_dice("2D6-3", spec));
    expect_group(spec.groups[0], 2, 6, -3);
    EXPECT_EQ(spec_to_string(spec), "2d6-3");

    ASSERT_TRUE(parse_dice("  2d6 + 2 , 3d10  ", spec));
    EXPECT_EQ(spec_to_string(spec), "2d6+2,3d10");

    ASSERT_TRUE(parse_dice("2d6+0", spec));
    EXPECT_EQ(spec_to_string(spec), "2d6");
}

TEST(Parse, RejectsBrokenText) {
    DiceSpec spec;
    ASSERT_TRUE(parse_dice("1d6", spec));
    EXPECT_FALSE(parse_dice("", spec));
    EXPECT_FALSE(parse_dice("   ", spec));
    EXPECT_FALSE(parse_dice("2d", spec));
    EXPECT_FALSE(parse_dice("2d6+", spec));
    EXPECT_FALSE(parse_dice("2d6+2,", spec));
    EXPECT_FALSE(parse_dice("2d6,,3d6", spec));
    EXPECT_FALSE(parse_dice("abc", spec));
    EXPECT_FALSE(parse_dice("0d6", spec));
    EXPECT_FALSE(parse_dice("2d0", spec));
    EXPECT_FALSE(parse_dice("-1d6", spec));
    EXPECT_FALSE(parse_dice("2d6+2 3d10", spec));
    EXPECT_FALSE(parse_dice("1d6+2147483648", spec));
    EXPECT_FALSE(parse_dice("12345678901d6", spec));
    ASSERT_EQ(spec.groups.size(), 1u);
    expect_group(spec.groups[0], 1, 6, 0);
}

TEST(Dice, StringAndSpecShareRolls) {
    DiceSpec spec;
    ASSERT_TRUE(parse_dice("2d6+2,3d10", spec));
    seed_dice(99);
    std::array<int, 10> from_text{};
    for (int& value : from_text) {
        value = dice("2d6+2,3d10");
    }
    seed_dice(99);
    for (int value : from_text) {
        EXPECT_EQ(dice(spec), value);
    }
}

TEST(Dice, RangeAndModifier) {
    EXPECT_EQ(dice_min(DiceSpec{}), 0);
    EXPECT_EQ(dice_max(DiceSpec{}), 0);

    DiceSpec mixed;
    ASSERT_TRUE(parse_dice("2d6+2,3d10", mixed));
    EXPECT_EQ(dice_min(mixed), 7);
    EXPECT_EQ(dice_max(mixed), 44);

    seed_dice(1);
    bool saw_low = false;
    bool saw_high = false;
    int above_one_group = 0;
    for (int i = 0; i < 1000; ++i) {
        int value = dice(mixed);
        EXPECT_GE(value, 7);
        EXPECT_LE(value, 44);
        if (value > 30) {
            ++above_one_group;
        }
    }
    EXPECT_GT(above_one_group, 0);

    seed_dice(1);
    for (int i = 0; i < 300; ++i) {
        int value = dice("1d6+10");
        EXPECT_GE(value, 11);
        EXPECT_LE(value, 16);
        saw_low = saw_low || value == 11;
        saw_high = saw_high || value == 16;
    }
    EXPECT_TRUE(saw_low);
    EXPECT_TRUE(saw_high);

    seed_dice(1);
    for (int i = 0; i < 100; ++i) {
        int value = dice("1d4-1");
        EXPECT_GE(value, 0);
        EXPECT_LE(value, 3);
    }
}

TEST(Dice, OneDieIsRoughlyUniform) {
    seed_dice(42);
    std::array<int, 7> hits{};
    constexpr int kRolls = 60000;
    for (int i = 0; i < kRolls; ++i) {
        int value = dice("1d6");
        ASSERT_GE(value, 1);
        ASSERT_LE(value, 6);
        ++hits[static_cast<std::size_t>(value)];
    }
    for (int face = 1; face <= 6; ++face) {
        EXPECT_GT(hits[static_cast<std::size_t>(face)], kRolls / 12);
        EXPECT_LT(hits[static_cast<std::size_t>(face)], kRolls / 3);
    }
}

TEST(Dice, TwoDicePeakInTheMiddle) {
    seed_dice(42);
    std::array<int, 13> hits{};
    constexpr int kRolls = 36000;
    for (int i = 0; i < kRolls; ++i) {
        int value = dice("2d6");
        ASSERT_GE(value, 2);
        ASSERT_LE(value, 12);
        ++hits[static_cast<std::size_t>(value)];
    }
    EXPECT_GT(hits[7], hits[6]);
    EXPECT_GT(hits[7], hits[8]);
    EXPECT_GT(hits[6], hits[2]);
    EXPECT_GT(hits[8], hits[12]);
    EXPECT_GT(hits[2], 0);
    EXPECT_GT(hits[12], 0);
}

TEST(Dice, ThreeDiceClusterAroundMean) {
    seed_dice(42);
    int tails = 0;
    int middle = 0;
    constexpr int kRolls = 20000;
    for (int i = 0; i < kRolls; ++i) {
        int value = dice("3d6");
        ASSERT_GE(value, 3);
        ASSERT_LE(value, 18);
        if (value == 3 || value == 18) {
            ++tails;
        }
        if (value == 10 || value == 11) {
            ++middle;
        }
    }
    EXPECT_GT(middle, tails * 5);
}
