#include <gtest/gtest.h>
#include <string>

namespace
{
    // AppController::HandleStockLevelMonitoring()의 판정식을 그대로 옮긴 순수 함수.
    // (판정 로직 자체를 테스트하기 위한 것으로, Controller/View 없이도 검증 가능하다.)
    std::string ClassifyStockLevel(int stock, int pending)
    {
        if (stock >= pending) return "여유";
        if (stock > 0) return "부족";
        return "고갈";
    }
}

TEST(StockLevelTest, Sufficient_StockGreaterOrEqualToPending_ReturnsSufficient)
{
    EXPECT_EQ(ClassifyStockLevel(100, 50), "여유");
}

TEST(StockLevelTest, Shortage_StockLessThanPendingButPositive_ReturnsShortage)
{
    EXPECT_EQ(ClassifyStockLevel(5, 10), "부족");
}

TEST(StockLevelTest, Depleted_StockZeroWithPositivePending_ReturnsDepleted)
{
    EXPECT_EQ(ClassifyStockLevel(0, 10), "고갈");
}

TEST(StockLevelTest, NoDemand_StockZeroAndPendingZero_ReturnsSufficientNotDepleted)
{
    EXPECT_EQ(ClassifyStockLevel(0, 0), "여유");
}
