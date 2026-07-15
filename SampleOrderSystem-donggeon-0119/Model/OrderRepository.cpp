#include "OrderRepository.h"
#include <iomanip>
#include <sstream>

Order& OrderRepository::Add(const std::string& sampleId, const std::string& customerName, int quantity)
{
    orders.emplace_back(GenerateNextId(), sampleId, customerName, quantity);
    return orders.back();
}

const std::vector<Order>& OrderRepository::GetAll() const
{
    return orders;
}

std::vector<const Order*> OrderRepository::FindByStatus(OrderStatus status) const
{
    std::vector<const Order*> result;
    for (const auto& order : orders)
    {
        if (order.GetStatus() == status)
        {
            result.push_back(&order);
        }
    }
    return result;
}

std::string OrderRepository::GenerateNextId()
{
    std::ostringstream oss;
    oss << "O-" << std::setw(3) << std::setfill('0') << nextOrderNumber;
    ++nextOrderNumber;
    return oss.str();
}
