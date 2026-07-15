#include "OrderRepository.h"
#include "../Util/OrderJsonUtil.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

OrderRepository::OrderRepository(std::filesystem::path filePath)
    : filePath(std::move(filePath))
{
    Load();
    RecoverNextOrderNumberFromLoadedData();
}

void OrderRepository::Load()
{
    if (!std::filesystem::exists(filePath))
    {
        return; // 최초 실행: 빈 목록으로 시작
    }

    std::ifstream in(filePath);
    std::stringstream buffer;
    buffer << in.rdbuf();

    bool ok = false;
    std::vector<Order> loaded = OrderJsonUtil::Deserialize(buffer.str(), ok);
    if (!ok)
    {
        std::cout << "[경고] " << filePath.filename().string()
                   << "을(를) 읽는 중 문제가 발생해 빈 목록으로 시작합니다.\n";
        return;
    }
    orders = std::move(loaded);
}

void OrderRepository::Save() const
{
    std::ofstream out(filePath);
    out << OrderJsonUtil::Serialize(orders);
}

void OrderRepository::RecoverNextOrderNumberFromLoadedData()
{
    int maxNumber = 0;
    for (const auto& order : orders)
    {
        const std::string& id = order.GetOrderId();
        const std::string prefix = "O-";
        if (id.rfind(prefix, 0) != 0)
        {
            continue;
        }
        try
        {
            int number = std::stoi(id.substr(prefix.size()));
            maxNumber = (std::max)(maxNumber, number);
        }
        catch (const std::exception&)
        {
            // 형식이 다른 ID는 채번 복구에서 무시한다.
        }
    }
    nextOrderNumber = maxNumber + 1;
}

std::string OrderRepository::GenerateNextId()
{
    std::ostringstream oss;
    oss << "O-" << std::setw(3) << std::setfill('0') << nextOrderNumber;
    ++nextOrderNumber;
    return oss.str();
}

Order& OrderRepository::Add(const std::string& sampleId, const std::string& customerName, int quantity)
{
    orders.emplace_back(GenerateNextId(), sampleId, customerName, quantity);
    Save();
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

Order* OrderRepository::FindById(const std::string& orderId)
{
    for (auto& order : orders)
    {
        if (order.GetOrderId() == orderId)
        {
            return &order;
        }
    }
    return nullptr;
}

const std::filesystem::path& OrderRepository::GetFilePath() const
{
    return filePath;
}

void OrderRepository::Reload()
{
    Load();
    RecoverNextOrderNumberFromLoadedData();
}

std::vector<const Order*> OrderRepository::GetProductionQueue() const
{
    std::vector<const Order*> queue = FindByStatus(OrderStatus::PRODUCING);
    std::stable_sort(queue.begin(), queue.end(),
        [](const Order* a, const Order* b)
        {
            return a->GetOrderedAt() < b->GetOrderedAt();
        });
    return queue;
}
