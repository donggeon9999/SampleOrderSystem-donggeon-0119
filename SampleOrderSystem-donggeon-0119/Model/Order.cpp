#include "Order.h"
#include "../Util/TimeUtil.h"

Order::Order(std::string orderId, std::string sampleId, std::string customerName, int quantity)
    : orderId(std::move(orderId))
    , sampleId(std::move(sampleId))
    , customerName(std::move(customerName))
    , quantity(quantity)
    , status(OrderStatus::RESERVED)
    , orderedAt(TimeUtil::NowTimestamp())
    , requiredProductionQuantity(-1)
    , productionStartedAt("")
{
}

Order::Order(std::string orderId, std::string sampleId, std::string customerName, int quantity,
             OrderStatus status, std::string orderedAt,
             int requiredProductionQuantity, std::string productionStartedAt)
    : orderId(std::move(orderId))
    , sampleId(std::move(sampleId))
    , customerName(std::move(customerName))
    , quantity(quantity)
    , status(status)
    , orderedAt(std::move(orderedAt))
    , requiredProductionQuantity(requiredProductionQuantity)
    , productionStartedAt(std::move(productionStartedAt))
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

int Order::GetRequiredProductionQuantity() const
{
    return requiredProductionQuantity;
}

void Order::SetRequiredProductionQuantity(int quantity)
{
    requiredProductionQuantity = quantity;
}

const std::string& Order::GetProductionStartedAt() const
{
    return productionStartedAt;
}

void Order::SetProductionStartedAt(std::string timestamp)
{
    productionStartedAt = std::move(timestamp);
}
