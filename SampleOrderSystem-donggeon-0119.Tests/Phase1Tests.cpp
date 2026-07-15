#include <gtest/gtest.h>
#include <filesystem>
#include "Model/Sample.h"
#include "Model/SampleRepository.h"

namespace
{
    std::filesystem::path MakeTempPath(const std::string& fileName)
    {
        std::filesystem::path path = std::filesystem::temp_directory_path() / fileName;
        std::filesystem::remove(path);
        return path;
    }
}

TEST(SampleTest, Constructor_SetsAllFields)
{
    Sample sample("S-001", "테스트", 0.5, 0.9, 10);
    EXPECT_EQ(sample.GetId(), "S-001");
    EXPECT_EQ(sample.GetName(), "테스트");
    EXPECT_DOUBLE_EQ(sample.GetAvgProductionTimeMin(), 0.5);
    EXPECT_DOUBLE_EQ(sample.GetYieldRate(), 0.9);
    EXPECT_EQ(sample.GetStock(), 10);
}

TEST(SampleTest, AddStock_IncreasesStock)
{
    Sample sample("S-001", "테스트", 1.0, 0.9, 10);
    sample.AddStock(5);
    EXPECT_EQ(sample.GetStock(), 15);
}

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

TEST(SampleRepositoryTest, Add_AssignsSequentialIds)
{
    SampleRepository repository(MakeTempPath("phase1_add_sequential.json"));

    // Add()는 std::vector 내부 참조를 반환하므로, 다음 Add() 호출로 재할당되면
    // 이전 참조가 무효화된다. 필요한 값은 다음 Add() 호출 전에 복사해둔다.
    std::string firstId = repository.Add("첫번째", 1.0, 0.9).GetId();
    std::string secondId = repository.Add("두번째", 1.0, 0.9).GetId();

    EXPECT_EQ(firstId, "S-001");
    EXPECT_EQ(secondId, "S-002");
    EXPECT_EQ(repository.GetAll().size(), 2u);
}

TEST(SampleRepositoryTest, Add_NewSample_StartsWithZeroStock)
{
    SampleRepository repository(MakeTempPath("phase1_zero_stock.json"));

    Sample& sample = repository.Add("신규", 1.0, 0.9);

    EXPECT_EQ(sample.GetStock(), 0);
}

TEST(SampleRepositoryTest, FindById_ExistingId_ReturnsSample)
{
    SampleRepository repository(MakeTempPath("phase1_findbyid_hit.json"));
    repository.Add("대상", 1.0, 0.9);

    Sample* found = repository.FindById("S-001");

    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->GetName(), "대상");
}

TEST(SampleRepositoryTest, FindById_MissingId_ReturnsNullptr)
{
    SampleRepository repository(MakeTempPath("phase1_findbyid_miss.json"));
    repository.Add("대상", 1.0, 0.9);

    EXPECT_EQ(repository.FindById("S-999"), nullptr);
}
