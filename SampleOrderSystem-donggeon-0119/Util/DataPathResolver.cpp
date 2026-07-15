#include "DataPathResolver.h"

namespace DataPathResolver
{
    namespace
    {
        namespace fs = std::filesystem;

        bool ContainsSolutionFile(const fs::path& dir)
        {
            std::error_code errorCode;
            for (const auto& entry : fs::directory_iterator(dir, errorCode))
            {
                if (entry.path().extension() == ".sln")
                {
                    return true;
                }
            }
            return false;
        }
    }

    std::filesystem::path ResolveDataDirectory()
    {
        namespace fs = std::filesystem;

        fs::path dir = fs::current_path();
        for (int depth = 0; depth < 6; ++depth)
        {
            if (ContainsSolutionFile(dir))
            {
                fs::path dataDir = dir / "data";
                fs::create_directories(dataDir);
                return dataDir;
            }

            fs::path parent = dir.parent_path();
            if (parent.empty() || parent == dir)
            {
                break;
            }
            dir = parent;
        }

        fs::path fallback = fs::current_path() / "data";
        fs::create_directories(fallback);
        return fallback;
    }
}
