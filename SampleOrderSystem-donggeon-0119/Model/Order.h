#pragma once
#include <string>
#include "OrderStatus.h"

// Phase 1에서는 자료구조만 정의한다. 실제 사용(OrderRepository, 승인/거절 등)은 Phase 4 이후.
class Order
{
public:
    Order(std::string orderId, std::string sampleId, std::string customerName, int quantity);

    const std::string& GetOrderId() const;
    const std::string& GetSampleId() const;
    const std::string& GetCustomerName() const;
    int GetQuantity() const;
    OrderStatus GetStatus() const;
    void SetStatus(OrderStatus status);
    const std::string& GetOrderedAt() const;

private:
    std::string orderId;
    std::string sampleId;
    std::string customerName;
    int quantity;
    OrderStatus status;
    std::string orderedAt;
};
