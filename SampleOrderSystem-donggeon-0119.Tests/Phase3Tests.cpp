#include <gtest/gtest.h>
#include <filesystem>
#include "Model/Sample.h"
#include "Model/SampleRepository.h"
#include "Util/SampleJsonUtil.h"

namespace
{
    std::filesystem::path MakeTempPath(const std::string& fileName)
    {
        std::filesystem::path path = std::filesystem::temp_directory_path() / fileName;
        std::filesystem::remove(path);
        return path;
    }
}

TEST(SampleJsonUtilTest, SerializeThenDeserialize_RoundTripsAllFields)
{
    std::vector<Sample> samples;
    samples.emplace_back("S-001", "실리콘 웨이퍼-8인치", 0.5, 0.92, 3);

    std::string json = SampleJsonUtil::Serialize(samples);

    bool ok = false;
    std::vector<Sample> loaded = SampleJsonUtil::Deserialize(json, ok);

    ASSERT_TRUE(ok);
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].GetId(), "S-001");
    EXPECT_EQ(loaded[0].GetName(), "실리콘 웨이퍼-8인치");
    EXPECT_DOUBLE_EQ(loaded[0].GetAvgProductionTimeMin(), 0.5);
    EXPECT_DOUBLE_EQ(loaded[0].GetYieldRate(), 0.92);
    EXPECT_EQ(loaded[0].GetStock(), 3);
}

TEST(SampleJsonUtilTest, Deserialize_MalformedJson_ReturnsNotOkAndEmpty)
{
    bool ok = true;
    std::vector<Sample> loaded = SampleJsonUtil::Deserialize("이것은 JSON이 아님", ok);

    EXPECT_FALSE(ok);
    EXPECT_TRUE(loaded.empty());
}

TEST(SampleRepositoryTest, ReloadFromFile_KeepsPersistedSamples)
{
    std::filesystem::path path = MakeTempPath("phase3_reload.json");

    {
        SampleRepository repository(path);
        repository.Add("첫번째", 0.5, 0.9);
    }

    SampleRepository reloaded(path);

    ASSERT_EQ(reloaded.GetAll().size(), 1u);
    EXPECT_EQ(reloaded.GetAll()[0].GetName(), "첫번째");
}

TEST(SampleRepositoryTest, ReloadFromFile_ContinuesIdNumberingFromMax)
{
    std::filesystem::path path = MakeTempPath("phase3_id_recovery.json");

    {
        SampleRepository repository(path);
        repository.Add("첫번째", 0.5, 0.9);
        repository.Add("두번째", 0.5, 0.9);
    }

    SampleRepository reloaded(path);
    Sample& third = reloaded.Add("세번째", 0.5, 0.9);

    EXPECT_EQ(third.GetId(), "S-003");
}

TEST(SampleRepositoryTest, MissingFile_StartsWithEmptyList)
{
    std::filesystem::path path = MakeTempPath("phase3_missing_file.json");

    SampleRepository repository(path);

    EXPECT_TRUE(repository.GetAll().empty());
}
