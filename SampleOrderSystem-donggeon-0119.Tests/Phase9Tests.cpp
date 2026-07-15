#include <gtest/gtest.h>
#include <cmath>
#include "Model/Order.h"
#include "Util/TimeUtil.h"
#include "Util/OrderJsonUtil.h"

TEST(TimeUtilTest, MinutesBetween_SameDay_ReturnsCorrectMinutes)
{
    double minutes = TimeUtil::MinutesBetween("2026-07-15 10:00:00", "2026-07-15 10:05:30");

    EXPECT_DOUBLE_EQ(minutes, 5.5);
}

TEST(TimeUtilTest, MinutesBetween_AcrossMidnight_ReturnsCorrectMinutes)
{
    double minutes = TimeUtil::MinutesBetween("2026-07-15 23:55:00", "2026-07-16 00:05:00");

    EXPECT_DOUBLE_EQ(minutes, 10.0);
}

TEST(OrderTest, RequiredProductionQuantity_DefaultsToMinusOne)
{
    Order order("O-001", "S-001", "고객A", 10);

    EXPECT_EQ(order.GetRequiredProductionQuantity(), -1);
}

TEST(OrderTest, SetRequiredProductionQuantity_UpdatesValue)
{
    Order order("O-001", "S-001", "고객A", 10);

    order.SetRequiredProductionQuantity(40);

    EXPECT_EQ(order.GetRequiredProductionQuantity(), 40);
}

TEST(OrderTest, ProductionStartedAt_DefaultsToEmpty)
{
    Order order("O-001", "S-001", "고객A", 10);

    EXPECT_TRUE(order.GetProductionStartedAt().empty());
}

TEST(OrderTest, SetProductionStartedAt_UpdatesValue)
{
    Order order("O-001", "S-001", "고객A", 10);

    order.SetProductionStartedAt("2026-07-15 14:00:00");

    EXPECT_EQ(order.GetProductionStartedAt(), "2026-07-15 14:00:00");
}

TEST(ProductionCalcTest, RequiredQuantity_ShortageDividedByYield_RoundsUp)
{
    int shortage = 20;
    double yieldRate = 0.5;

    int required = static_cast<int>(std::ceil(shortage / yieldRate));

    EXPECT_EQ(required, 40);
}

TEST(ProductionCalcTest, RequiredQuantity_NotEvenlyDivisible_RoundsUp)
{
    int shortage = 21;
    double yieldRate = 0.5;

    int required = static_cast<int>(std::ceil(shortage / yieldRate));

    EXPECT_EQ(required, 42);
}

TEST(OrderJsonUtilTest, SerializeThenDeserialize_PreservesProductionFields)
{
    std::vector<Order> orders;
    orders.emplace_back("O-001", "S-001", "고객A", 120, OrderStatus::PRODUCING,
        "2026-07-15 14:00:00", 40, "2026-07-15 14:00:03");

    std::string json = OrderJsonUtil::Serialize(orders);

    bool ok = false;
    std::vector<Order> loaded = OrderJsonUtil::Deserialize(json, ok);

    ASSERT_TRUE(ok);
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].GetRequiredProductionQuantity(), 40);
    EXPECT_EQ(loaded[0].GetProductionStartedAt(), "2026-07-15 14:00:03");
}

TEST(OrderJsonUtilTest, Deserialize_MissingProductionFields_DefaultsToSentinelValues)
{
    std::string legacyJson =
        "[\n"
        "  {\n"
        "    \"orderId\": \"O-001\",\n"
        "    \"sampleId\": \"S-001\",\n"
        "    \"customerName\": \"고객A\",\n"
        "    \"quantity\": 100,\n"
        "    \"status\": \"PRODUCING\",\n"
        "    \"orderedAt\": \"2026-07-15 16:22:49\"\n"
        "  }\n"
        "]\n";

    bool ok = false;
    std::vector<Order> loaded = OrderJsonUtil::Deserialize(legacyJson, ok);

    ASSERT_TRUE(ok);
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].GetRequiredProductionQuantity(), -1);
    EXPECT_TRUE(loaded[0].GetProductionStartedAt().empty());
}
