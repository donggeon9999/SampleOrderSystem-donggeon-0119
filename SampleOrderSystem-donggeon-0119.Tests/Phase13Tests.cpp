#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <thread>
#include <chrono>
#include "Util/FileWatcher.h"

namespace
{
    std::filesystem::path MakeTempPath(const std::string& fileName)
    {
        std::filesystem::path path = std::filesystem::temp_directory_path() / fileName;
        std::filesystem::remove(path);
        return path;
    }

    void WriteFile(const std::filesystem::path& path, const std::string& content)
    {
        std::ofstream out(path);
        out << content;
    }
}

TEST(FileWatcherTest, FirstCall_AlwaysReturnsFalse)
{
    std::filesystem::path path = MakeTempPath("phase13_first_call.json");
    WriteFile(path, "{}");

    FileWatcher watcher(path);

    EXPECT_FALSE(watcher.HasChanged());
}

TEST(FileWatcherTest, NoModification_ReturnsFalse)
{
    std::filesystem::path path = MakeTempPath("phase13_no_modification.json");
    WriteFile(path, "{}");

    FileWatcher watcher(path);
    watcher.HasChanged(); // 기준선 설정

    EXPECT_FALSE(watcher.HasChanged());
}

TEST(FileWatcherTest, AfterModification_ReturnsTrueOnce)
{
    std::filesystem::path path = MakeTempPath("phase13_after_modification.json");
    WriteFile(path, "{}");

    FileWatcher watcher(path);
    watcher.HasChanged(); // 기준선 설정

    // 일부 파일시스템은 mtime 해상도가 낮으므로(예: 1~2초 단위), 확실히 갱신되도록 살짝 대기 후 다시 쓴다.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    WriteFile(path, "{\"changed\": true}");
    auto changedTime = std::filesystem::file_time_type::clock::now();
    std::filesystem::last_write_time(path, changedTime + std::chrono::seconds(2));

    EXPECT_TRUE(watcher.HasChanged());
    EXPECT_FALSE(watcher.HasChanged());
}

TEST(FileWatcherTest, MissingFile_ReturnsFalse)
{
    std::filesystem::path path = MakeTempPath("phase13_missing_file.json");

    FileWatcher watcher(path);

    EXPECT_FALSE(watcher.HasChanged());
    EXPECT_FALSE(watcher.HasChanged());
}
