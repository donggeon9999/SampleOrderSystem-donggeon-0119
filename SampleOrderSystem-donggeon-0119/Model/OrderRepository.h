#pragma once
#include <string>
#include <vector>
#include "Order.h"

class OrderRepository
{
public:
    Order& Add(const std::string& sampleId, const std::string& customerName, int quantity);

    const std::vector<Order>& GetAll() const;
    std::vector<const Order*> FindByStatus(OrderStatus status) const;

private:
    std::vector<Order> orders;
    int nextOrderNumber = 1;

    std::string GenerateNextId();
};
