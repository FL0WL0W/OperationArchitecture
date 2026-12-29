#include "gtest/gtest.h"
#include "VariableMap.h"

using namespace OperationArchitecture;

namespace
{
    TEST(VariableMapTests, UsesContiguousOneBasedIds)
    {
        VariableMap map;
        EXPECT_EQ(nullptr, map.Get(1));
        map.Initialize(3);
        EXPECT_EQ(nullptr, map.Get(0));
        ASSERT_NE(nullptr, map.Get(1));
        EXPECT_EQ(map.Get(1) + 1, map.Get(2));
        EXPECT_EQ(map.Get(1) + 2, map.Get(3));
        EXPECT_EQ(nullptr, map.Get(4));
        EXPECT_EQ(nullptr, map.Get(UINT32_MAX));

        Variable *first = map.Get(1);
        *first = 3.5f;
        EXPECT_EQ(first, map.Get(1));
        EXPECT_FLOAT_EQ(3.5f, static_cast<float>(*map.Get(1)));
        EXPECT_EQ(VOID, map.Get(2)->Type);
    }

    TEST(VariableMapTests, ReleasesOwnedValuesAndResetsSlotsBetweenTunes)
    {
        struct BigValue { uint8_t bytes[VARIABLE_VALUE_SIZE + 1]; };
        VariableMap map;
        map.Initialize(2);
        *map.Get(1) = BigValue{};
        *map.Get(2) = 42;
        map.Initialize(2);
        EXPECT_EQ(VOID, map.Get(1)->Type);
        EXPECT_EQ(VOID, map.Get(2)->Type);

        *map.Get(2) = BigValue{};
        map.Clear();
        map.Clear();
        EXPECT_EQ(nullptr, map.Get(1));
        map.Initialize(1);
        EXPECT_EQ(nullptr, map.Get(2));
        map.Initialize(0);
        EXPECT_EQ(nullptr, map.Get(1));
    }
}
