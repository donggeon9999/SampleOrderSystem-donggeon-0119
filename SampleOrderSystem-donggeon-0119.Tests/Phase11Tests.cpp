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

TEST(OrderRepositoryTest, FindByStatus_ExcludesRejectedWhenQueryingOtherStatuses)
{
    OrderRepository repository(MakeTempPath("phase11_excludes_rejected.json"));
    std::string reservedId = repository.Add("S-001", "고객A", 10).GetOrderId();
    std::string rejectedId = repository.Add("S-001", "고객B", 5).GetOrderId();
    repository.FindById(rejectedId)->SetStatus(OrderStatus::REJECTED);

    auto reserved = repository.FindByStatus(OrderStatus::RESERVED);
    auto producing = repository.FindByStatus(OrderStatus::PRODUCING);
    auto confirmed = repository.FindByStatus(OrderStatus::CONFIRMED);
    auto release = repository.FindByStatus(OrderStatus::RELEASE);

    ASSERT_EQ(reserved.size(), 1u);
    EXPECT_EQ(reserved.front()->GetOrderId(), reservedId);
    EXPECT_TRUE(producing.empty());
    EXPECT_TRUE(confirmed.empty());
    EXPECT_TRUE(release.empty());
}
