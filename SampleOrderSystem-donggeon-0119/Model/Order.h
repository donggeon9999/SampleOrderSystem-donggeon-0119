#pragma once
#include <string>
#include "OrderStatus.h"

// Phase 1에서는 자료구조만 정의한다. 실제 사용(OrderRepository, 승인/거절 등)은 Phase 4 이후.
class Order
{
public:
    // 신규 주문 접수용: 항상 RESERVED + 현재시각으로 초기화
    Order(std::string orderId, std::string sampleId, std::string customerName, int quantity);

    // JSON 로드(재구성) 전용: 저장되어 있던 status/orderedAt을 그대로 복원
    Order(std::string orderId, std::string sampleId, std::string customerName, int quantity,
          OrderStatus status, std::string orderedAt);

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
