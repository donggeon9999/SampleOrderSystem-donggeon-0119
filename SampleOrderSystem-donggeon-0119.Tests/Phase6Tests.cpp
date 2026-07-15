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

TEST(OrderRepositoryTest, FindById_ExistingId_ReturnsOrder)
{
    OrderRepository repository(MakeTempPath("phase6_findbyid_hit.json"));
    Order& added = repository.Add("S-001", "고객A", 10);

    Order* found = repository.FindById(added.GetOrderId());

    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->GetCustomerName(), "고객A");
}

TEST(OrderRepositoryTest, FindById_MissingId_ReturnsNullptr)
{
    OrderRepository repository(MakeTempPath("phase6_findbyid_miss.json"));
    repository.Add("S-001", "고객A", 10);

    EXPECT_EQ(repository.FindById("O-999"), nullptr);
}

TEST(OrderRepositoryTest, FindById_ReturnsMutablePointer_ApprovalUpdatesStatus)
{
    OrderRepository repository(MakeTempPath("phase6_mutable_pointer.json"));
    Order& added = repository.Add("S-001", "고객A", 10);

    Order* found = repository.FindById(added.GetOrderId());
    ASSERT_NE(found, nullptr);
    found->SetStatus(OrderStatus::CONFIRMED);

    EXPECT_EQ(repository.FindById(added.GetOrderId())->GetStatus(), OrderStatus::CONFIRMED);
}
