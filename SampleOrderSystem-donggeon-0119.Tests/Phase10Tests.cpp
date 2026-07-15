#include <gtest/gtest.h>
#include "Model/OrderStatus.h"
#include "Model/Order.h"

TEST(OrderStatusTest, ToString_Release_ReturnsReleaseText)
{
    EXPECT_STREQ(ToString(OrderStatus::RELEASE), "RELEASE");
}

TEST(OrderStatusTest, FromString_Release_RoundTrips)
{
    EXPECT_EQ(OrderStatusFromString("RELEASE"), OrderStatus::RELEASE);
}

TEST(OrderTest, SetStatus_Release_UpdatesStatus)
{
    Order order("O-001", "S-001", "고객A", 10, OrderStatus::CONFIRMED, "2026-01-01 09:00:00");

    order.SetStatus(OrderStatus::RELEASE);

    EXPECT_EQ(order.GetStatus(), OrderStatus::RELEASE);
}
