#include "SampleRepository.h"
#include "../Util/SampleJsonUtil.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
    std::string ToLower(const std::string& text)
    {
        std::string result = text;
        std::transform(result.begin(), result.end(), result.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return result;
    }
}

SampleRepository::SampleRepository(std::filesystem::path filePath)
    : filePath(std::move(filePath))
{
    Load();
    RecoverNextSampleNumberFromLoadedData();
}

void SampleRepository::Load()
{
    if (!std::filesystem::exists(filePath))
    {
        return; // 최초 실행: 빈 목록으로 시작
    }

    std::ifstream in(filePath);
    std::stringstream buffer;
    buffer << in.rdbuf();

    bool ok = false;
    std::vector<Sample> loaded = SampleJsonUtil::Deserialize(buffer.str(), ok);
    if (!ok)
    {
        std::cout << "[경고] " << filePath.filename().string()
                   << "을(를) 읽는 중 문제가 발생해 빈 목록으로 시작합니다.\n";
        return;
    }
    samples = std::move(loaded);
}

void SampleRepository::Save() const
{
    std::ofstream out(filePath);
    out << SampleJsonUtil::Serialize(samples);
}

void SampleRepository::RecoverNextSampleNumberFromLoadedData()
{
    int maxNumber = 0;
    for (const auto& sample : samples)
    {
        const std::string& id = sample.GetId();
        const std::string prefix = "S-";
        if (id.rfind(prefix, 0) != 0)
        {
            continue;
        }
        try
        {
            int number = std::stoi(id.substr(prefix.size()));
            maxNumber = (std::max)(maxNumber, number);
        }
        catch (const std::exception&)
        {
            // 형식이 다른 ID는 채번 복구에서 무시한다.
        }
    }
    nextSampleNumber = maxNumber + 1;
}

std::string SampleRepository::GenerateNextId()
{
    std::ostringstream oss;
    oss << "S-" << std::setw(3) << std::setfill('0') << nextSampleNumber;
    ++nextSampleNumber;
    return oss.str();
}

Sample& SampleRepository::Add(const std::string& name, double avgProductionTimeMin, double yieldRate)
{
    samples.emplace_back(GenerateNextId(), name, avgProductionTimeMin, yieldRate, 0);
    Save();
    return samples.back();
}

const std::vector<Sample>& SampleRepository::GetAll() const
{
    return samples;
}

Sample* SampleRepository::FindById(const std::string& id)
{
    for (auto& sample : samples)
    {
        if (sample.GetId() == id)
        {
            return &sample;
        }
    }
    return nullptr;
}

const std::filesystem::path& SampleRepository::GetFilePath() const
{
    return filePath;
}

void SampleRepository::Reload()
{
    Load();
    RecoverNextSampleNumberFromLoadedData();
}

std::vector<const Sample*> SampleRepository::FindByNameKeyword(const std::string& keyword) const
{
    std::vector<const Sample*> result;
    std::string lowerKeyword = ToLower(keyword);
    for (const auto& sample : samples)
    {
        if (ToLower(sample.GetName()).find(lowerKeyword) != std::string::npos)
        {
            result.push_back(&sample);
        }
    }
    return result;
}
