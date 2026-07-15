#include <gtest/gtest.h>
#include <filesystem>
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

TEST(SampleRepositoryTest, FindByNameKeyword_CaseInsensitiveSubstring_Matches)
{
    SampleRepository repository(MakeTempPath("phase2_case_insensitive.json"));
    repository.Add("GaN 에피택셜-4인치", 1.0, 0.9);
    repository.Add("SiC 웨이퍼", 1.0, 0.9);

    auto results = repository.FindByNameKeyword("gan");

    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results.front()->GetName(), "GaN 에피택셜-4인치");
}

TEST(SampleRepositoryTest, FindByNameKeyword_EmptyKeyword_ReturnsAll)
{
    SampleRepository repository(MakeTempPath("phase2_empty_keyword.json"));
    repository.Add("첫번째", 1.0, 0.9);
    repository.Add("두번째", 1.0, 0.9);

    auto results = repository.FindByNameKeyword("");

    EXPECT_EQ(results.size(), 2u);
}

TEST(SampleRepositoryTest, FindByNameKeyword_NoMatch_ReturnsEmpty)
{
    SampleRepository repository(MakeTempPath("phase2_no_match.json"));
    repository.Add("첫번째", 1.0, 0.9);

    auto results = repository.FindByNameKeyword("존재하지않음");

    EXPECT_TRUE(results.empty());
}
