#include <gtest/gtest.h>
#include <filesystem>
#include "Model/OrderRepository.h"

namespace
{
    std::filesystem::path MakeTempPath(const std::string& fileName)
    {
        std::filesystem::path path = std::filesystem::temp_directory_path() / fileName;
        std::filesystem::remove(path);
        return path;
    }
}

TEST(OrderRepositoryTest, Add_AssignsSequentialIds)
{
    OrderRepository repository(MakeTempPath("phase4_add_sequential.json"));

    // Add()는 std::vector 내부 참조를 반환하므로, 다음 Add() 호출로 재할당되면
    // 이전 참조가 무효화된다. 필요한 값은 다음 Add() 호출 전에 복사해둔다.
    std::string firstId = repository.Add("S-001", "고객A", 10).GetOrderId();
    std::string secondId = repository.Add("S-001", "고객B", 5).GetOrderId();

    EXPECT_EQ(firstId, "O-001");
    EXPECT_EQ(secondId, "O-002");
}

TEST(OrderRepositoryTest, Add_NewOrder_StartsAsReserved)
{
    OrderRepository repository(MakeTempPath("phase4_starts_reserved.json"));

    Order& order = repository.Add("S-001", "고객A", 10);

    EXPECT_EQ(order.GetStatus(), OrderStatus::RESERVED);
}

TEST(OrderRepositoryTest, FindByStatus_ReturnsOnlyMatchingOrders)
{
    OrderRepository repository(MakeTempPath("phase4_find_by_status.json"));
    std::string reservedId = repository.Add("S-001", "고객A", 10).GetOrderId();
    std::string toConfirmId = repository.Add("S-001", "고객B", 5).GetOrderId();
    repository.FindById(toConfirmId)->SetStatus(OrderStatus::CONFIRMED);

    auto reservedOnly = repository.FindByStatus(OrderStatus::RESERVED);

    ASSERT_EQ(reservedOnly.size(), 1u);
    EXPECT_EQ(reservedOnly.front()->GetOrderId(), reservedId);
}
