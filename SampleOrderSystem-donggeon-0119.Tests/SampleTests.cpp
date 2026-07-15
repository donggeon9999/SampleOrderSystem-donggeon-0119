#include <gtest/gtest.h>
#include "Model/Sample.h"

TEST(SampleTest, RemoveStock_InsufficientStock_ReturnsFalseAndDoesNotChangeStock)
{
    Sample sample("S-001", "테스트", 1.0, 0.9, 10);
    EXPECT_FALSE(sample.RemoveStock(20));
    EXPECT_EQ(sample.GetStock(), 10);
}

TEST(SampleTest, RemoveStock_SufficientStock_DeductsStock)
{
    Sample sample("S-001", "테스트", 1.0, 0.9, 10);
    EXPECT_TRUE(sample.RemoveStock(10));
    EXPECT_EQ(sample.GetStock(), 0);
}
