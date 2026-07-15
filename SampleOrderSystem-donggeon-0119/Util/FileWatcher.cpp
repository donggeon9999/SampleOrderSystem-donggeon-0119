#include "FileWatcher.h"

FileWatcher::FileWatcher(std::filesystem::path filePath)
    : filePath(std::move(filePath))
{
}

bool FileWatcher::HasChanged()
{
    if (!std::filesystem::exists(filePath))
    {
        return false;
    }

    auto currentWriteTime = std::filesystem::last_write_time(filePath);

    if (!hasBaseline)
    {
        lastWriteTime = currentWriteTime;
        hasBaseline = true;
        return false;
    }

    if (currentWriteTime != lastWriteTime)
    {
        lastWriteTime = currentWriteTime;
        return true;
    }
    return false;
}
