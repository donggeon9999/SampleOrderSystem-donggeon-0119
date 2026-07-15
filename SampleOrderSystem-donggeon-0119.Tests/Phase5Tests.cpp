#include <gtest/gtest.h>
#include <filesystem>
#include "Model/Order.h"
#include "Model/OrderRepository.h"
#include "Util/OrderJsonUtil.h"

namespace
{
    std::filesystem::path MakeTempPath(const std::string& fileName)
    {
        std::filesystem::path path = std::filesystem::temp_directory_path() / fileName;
        std::filesystem::remove(path);
        return path;
    }
}

TEST(OrderJsonUtilTest, SerializeThenDeserialize_PreservesStatusAndOrderedAt)
{
    std::vector<Order> orders;
    orders.emplace_back("O-001", "S-001", "고객A", 10, OrderStatus::CONFIRMED, "2026-01-01 09:00:00");

    std::string json = OrderJsonUtil::Serialize(orders);

    bool ok = false;
    std::vector<Order> loaded = OrderJsonUtil::Deserialize(json, ok);

    ASSERT_TRUE(ok);
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].GetOrderId(), "O-001");
    EXPECT_EQ(loaded[0].GetSampleId(), "S-001");
    EXPECT_EQ(loaded[0].GetCustomerName(), "고객A");
    EXPECT_EQ(loaded[0].GetQuantity(), 10);
    EXPECT_EQ(loaded[0].GetStatus(), OrderStatus::CONFIRMED);
    EXPECT_EQ(loaded[0].GetOrderedAt(), "2026-01-01 09:00:00");
}

TEST(OrderJsonUtilTest, Deserialize_MalformedJson_ReturnsNotOkAndEmpty)
{
    bool ok = true;
    std::vector<Order> loaded = OrderJsonUtil::Deserialize("이것은 JSON이 아님", ok);

    EXPECT_FALSE(ok);
    EXPECT_TRUE(loaded.empty());
}

TEST(OrderRepositoryTest, ReloadFromFile_KeepsStatusAndOrderedAt)
{
    std::filesystem::path path = MakeTempPath("phase5_reload.json");
    std::string orderedAt;

    {
        OrderRepository repository(path);
        Order& order = repository.Add("S-001", "고객A", 10);
        order.SetStatus(OrderStatus::CONFIRMED);
        repository.Save();
        orderedAt = order.GetOrderedAt();
    }

    OrderRepository reloaded(path);

    ASSERT_EQ(reloaded.GetAll().size(), 1u);
    EXPECT_EQ(reloaded.GetAll()[0].GetStatus(), OrderStatus::CONFIRMED);
    EXPECT_EQ(reloaded.GetAll()[0].GetOrderedAt(), orderedAt);
}

TEST(OrderRepositoryTest, ReloadFromFile_ContinuesIdNumberingFromMax)
{
    std::filesystem::path path = MakeTempPath("phase5_id_recovery.json");

    {
        OrderRepository repository(path);
        repository.Add("S-001", "고객A", 10);
        repository.Add("S-001", "고객B", 5);
    }

    OrderRepository reloaded(path);
    Order& third = reloaded.Add("S-001", "고객C", 1);

    EXPECT_EQ(third.GetOrderId(), "O-003");
}
