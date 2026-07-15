#include "SampleRepository.h"
#include <iomanip>
#include <sstream>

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
