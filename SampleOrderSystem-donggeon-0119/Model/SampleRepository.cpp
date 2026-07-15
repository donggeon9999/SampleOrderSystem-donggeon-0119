#include "SampleRepository.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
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
