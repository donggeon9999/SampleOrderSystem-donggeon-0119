#include "Order.h"
#include <ctime>
#include <iomanip>
#include <sstream>

namespace
{
    std::string CurrentTimestamp()
    {
        std::time_t now = std::time(nullptr);
        std::tm localTime{};
        localtime_s(&localTime, &now);

        std::ostringstream oss;
        oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }
}

Order::Order(std::string orderId, std::string sampleId, std::string customerName, int quantity)
    : orderId(std::move(orderId))
    , sampleId(std::move(sampleId))
    , customerName(std::move(customerName))
    , quantity(quantity)
    , status(OrderStatus::RESERVED)
    , orderedAt(CurrentTimestamp())
{
}

Order::Order(std::string orderId, std::string sampleId, std::string customerName, int quantity,
             OrderStatus status, std::string orderedAt)
    : orderId(std::move(orderId))
    , sampleId(std::move(sampleId))
    , customerName(std::move(customerName))
    , quantity(quantity)
    , status(status)
    , orderedAt(std::move(orderedAt))
{
}

const std::string& Order::GetOrderId() const
{
    return orderId;
}

const std::string& Order::GetSampleId() const
{
    return sampleId;
}

const std::string& Order::GetCustomerName() const
{
    return customerName;
}

int Order::GetQuantity() const
{
    return quantity;
}

OrderStatus Order::GetStatus() const
{
    return status;
}

void Order::SetStatus(OrderStatus newStatus)
{
    status = newStatus;
}

const std::string& Order::GetOrderedAt() const
{
    return orderedAt;
}
