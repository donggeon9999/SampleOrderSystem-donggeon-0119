#include "TimeUtil.h"
#include <ctime>
#include <iomanip>
#include <sstream>

namespace TimeUtil
{
    namespace
    {
        std::time_t ParseTimestamp(const std::string& text)
        {
            std::tm tm{};
            std::istringstream iss(text);
            iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
            return std::mktime(&tm);
        }
    }

    std::string NowTimestamp()
    {
        std::time_t now = std::time(nullptr);
        std::tm localTime{};
        localtime_s(&localTime, &now);

        std::ostringstream oss;
        oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    double MinutesBetween(const std::string& from, const std::string& to)
    {
        std::time_t fromTime = ParseTimestamp(from);
        std::time_t toTime = ParseTimestamp(to);
        return std::difftime(toTime, fromTime) / 60.0;
    }
}
