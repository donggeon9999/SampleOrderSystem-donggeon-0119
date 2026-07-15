#pragma once
#include <string>

class Sample
{
public:
    Sample(std::string id, std::string name, double avgProductionTimeMin, double yieldRate, int stock = 0);

    const std::string& GetId() const;
    const std::string& GetName() const;
    double GetAvgProductionTimeMin() const;
    double GetYieldRate() const;
    int GetStock() const;

    void AddStock(int amount);
    bool RemoveStock(int amount);

private:
    std::string id;
    std::string name;
    double avgProductionTimeMin;
    double yieldRate;
    int stock;
};
