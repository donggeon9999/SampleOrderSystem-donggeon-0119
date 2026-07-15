#pragma once
#include <filesystem>

// 파일의 마지막 수정 시각(mtime)을 기준으로 변경 여부를 감지하는 최소 유틸리티.
class FileWatcher
{
public:
    explicit FileWatcher(std::filesystem::path filePath);

    // 마지막 확인 이후 파일이 변경되었으면 true (내부 기준 시각도 갱신한다).
    // 최초 호출은 항상 false를 반환한다 (기준선 설정으로 취급).
    bool HasChanged();

private:
    std::filesystem::path filePath;
    std::filesystem::file_time_type lastWriteTime{};
    bool hasBaseline = false;
};
