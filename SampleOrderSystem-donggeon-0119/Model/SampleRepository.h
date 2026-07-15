#pragma once
#include <string>
#include <vector>
#include "Sample.h"

// Phase 3에서 파일 기반 영속성으로 내부 구현이 교체될 예정이므로,
// public 인터페이스(시그니처)는 유지한 채 구현만 바뀔 수 있어야 한다.
class SampleRepository
{
public:
    Sample& Add(const std::string& name, double avgProductionTimeMin, double yieldRate);

    const std::vector<Sample>& GetAll() const;
    Sample* FindById(const std::string& id);

    // 이름에 keyword가 대소문자 무시하고 포함되는 시료들을 반환한다 (조회 전용이므로 const 포인터)
    std::vector<const Sample*> FindByNameKeyword(const std::string& keyword) const;

private:
    std::vector<Sample> samples;
    int nextSampleNumber = 1;

    std::string GenerateNextId();
};
