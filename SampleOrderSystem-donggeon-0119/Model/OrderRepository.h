#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "Order.h"

class OrderRepository
{
public:
    explicit OrderRepository(std::filesystem::path filePath);

    Order& Add(const std::string& sampleId, const std::string& customerName, int quantity);

    const std::vector<Order>& GetAll() const;
    std::vector<const Order*> FindByStatus(OrderStatus status) const;
    Order* FindById(const std::string& orderId);
    std::vector<const Order*> GetProductionQueue() const;

    void Save() const;

private:
    std::filesystem::path filePath;
    std::vector<Order> orders;
    int nextOrderNumber = 1;

    std::string GenerateNextId();
    void Load();
    void RecoverNextOrderNumberFromLoadedData();
};
