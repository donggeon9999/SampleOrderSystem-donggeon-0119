#include "Sample.h"

Sample::Sample(std::string id, std::string name, double avgProductionTimeMin, double yieldRate, int stock)
    : id(std::move(id))
    , name(std::move(name))
    , avgProductionTimeMin(avgProductionTimeMin)
    , yieldRate(yieldRate)
    , stock(stock)
{
}

const std::string& Sample::GetId() const
{
    return id;
}

const std::string& Sample::GetName() const
{
    return name;
}

double Sample::GetAvgProductionTimeMin() const
{
    return avgProductionTimeMin;
}

double Sample::GetYieldRate() const
{
    return yieldRate;
}

int Sample::GetStock() const
{
    return stock;
}

void Sample::AddStock(int amount)
{
    stock += amount;
}

bool Sample::RemoveStock(int amount)
{
    if (amount > stock)
    {
        return false;
    }
    stock -= amount;
    return true;
}
