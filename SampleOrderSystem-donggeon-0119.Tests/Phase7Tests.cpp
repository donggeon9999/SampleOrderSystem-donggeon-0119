#include <gtest/gtest.h>
#include <fstream>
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

    void WriteOrders(const std::filesystem::path& path, const std::vector<Order>& orders)
    {
        std::ofstream out(path);
        out << OrderJsonUtil::Serialize(orders);
    }
}

TEST(OrderRepositoryTest, GetProductionQueue_ReturnsOnlyProducingOrders)
{
    std::filesystem::path path = MakeTempPath("phase7_only_producing.json");
    std::vector<Order> orders;
    orders.emplace_back("O-001", "S-001", "고객A", 10, OrderStatus::PRODUCING, "2026-01-01 09:00:00");
    orders.emplace_back("O-002", "S-001", "고객B", 5, OrderStatus::RESERVED, "2026-01-01 09:01:00");
    WriteOrders(path, orders);

    OrderRepository repository(path);
    auto queue = repository.GetProductionQueue();

    ASSERT_EQ(queue.size(), 1u);
    EXPECT_EQ(queue.front()->GetOrderId(), "O-001");
}

TEST(OrderRepositoryTest, GetProductionQueue_SortsByOrderedAtAscending_FIFO)
{
    std::filesystem::path path = MakeTempPath("phase7_fifo_order.json");
    std::vector<Order> orders;
    // 파일에는 접수시각 역순(늦은 것 먼저)으로 저장 — 큐 조회 시 오름차순(FIFO)으로 재정렬되어야 한다.
    orders.emplace_back("O-003", "S-001", "고객C", 1, OrderStatus::PRODUCING, "2026-01-01 09:02:00");
    orders.emplace_back("O-001", "S-001", "고객A", 1, OrderStatus::PRODUCING, "2026-01-01 09:00:00");
    orders.emplace_back("O-002", "S-001", "고객B", 1, OrderStatus::PRODUCING, "2026-01-01 09:01:00");
    WriteOrders(path, orders);

    OrderRepository repository(path);
    auto queue = repository.GetProductionQueue();

    ASSERT_EQ(queue.size(), 3u);
    EXPECT_EQ(queue[0]->GetOrderId(), "O-001");
    EXPECT_EQ(queue[1]->GetOrderId(), "O-002");
    EXPECT_EQ(queue[2]->GetOrderId(), "O-003");
}

TEST(OrderRepositoryTest, GetProductionQueue_NoProducingOrders_ReturnsEmpty)
{
    std::filesystem::path path = MakeTempPath("phase7_empty_queue.json");
    OrderRepository repository(path);
    repository.Add("S-001", "고객A", 10);

    EXPECT_TRUE(repository.GetProductionQueue().empty());
}
