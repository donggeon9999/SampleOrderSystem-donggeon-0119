#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "Sample.h"

// public 인터페이스(시그니처)는 Phase 1~2와 동일하게 유지한 채,
// 내부 저장소만 파일(JSON) 기반으로 구현한다.
class SampleRepository
{
public:
    explicit SampleRepository(std::filesystem::path filePath);

    Sample& Add(const std::string& name, double avgProductionTimeMin, double yieldRate);

    const std::vector<Sample>& GetAll() const;
    Sample* FindById(const std::string& id);

    // 이름에 keyword가 대소문자 무시하고 포함되는 시료들을 반환한다 (조회 전용이므로 const 포인터)
    std::vector<const Sample*> FindByNameKeyword(const std::string& keyword) const;

    void Save() const;

    // 실시간 대시보드(Phase 13)용: 감시 대상 경로 조회, 외부 변경분 재로드
    const std::filesystem::path& GetFilePath() const;
    void Reload();

private:
    std::filesystem::path filePath;
    std::vector<Sample> samples;
    int nextSampleNumber = 1;

    std::string GenerateNextId();
    void Load();
    void RecoverNextSampleNumberFromLoadedData();
};
