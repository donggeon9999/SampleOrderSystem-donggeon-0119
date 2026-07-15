#pragma once
#include <string>

// "YYYY-MM-DD HH:MM:SS" 포맷 문자열을 다루는 최소 시각 유틸리티.
namespace TimeUtil
{
    std::string NowTimestamp();

    // from, to는 모두 NowTimestamp()와 같은 포맷. (to - from)을 분 단위로 반환.
    double MinutesBetween(const std::string& from, const std::string& to);
}
