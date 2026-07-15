#include <gtest/gtest.h>
#include "Model/OrderStatus.h"
#include "Model/Order.h"

TEST(OrderStatusTest, ToString_ReturnsExpectedTextForEachStatus)
{
    EXPECT_STREQ(ToString(OrderStatus::RESERVED), "RESERVED");
    EXPECT_STREQ(ToString(OrderStatus::REJECTED), "REJECTED");
    EXPECT_STREQ(ToString(OrderStatus::PRODUCING), "PRODUCING");
    EXPECT_STREQ(ToString(OrderStatus::CONFIRMED), "CONFIRMED");
    EXPECT_STREQ(ToString(OrderStatus::RELEASE), "RELEASE");
}

TEST(OrderStatusTest, FromString_RoundTripsForEachStatus)
{
    EXPECT_EQ(OrderStatusFromString("RESERVED"), OrderStatus::RESERVED);
    EXPECT_EQ(OrderStatusFromString("REJECTED"), OrderStatus::REJECTED);
    EXPECT_EQ(OrderStatusFromString("PRODUCING"), OrderStatus::PRODUCING);
    EXPECT_EQ(OrderStatusFromString("CONFIRMED"), OrderStatus::CONFIRMED);
    EXPECT_EQ(OrderStatusFromString("RELEASE"), OrderStatus::RELEASE);
}

TEST(OrderTest, SetStatus_Rejected_UpdatesStatus)
{
    Order order("O-001", "S-001", "고객A", 10);
    ASSERT_EQ(order.GetStatus(), OrderStatus::RESERVED);

    order.SetStatus(OrderStatus::REJECTED);

    EXPECT_EQ(order.GetStatus(), OrderStatus::REJECTED);
}
