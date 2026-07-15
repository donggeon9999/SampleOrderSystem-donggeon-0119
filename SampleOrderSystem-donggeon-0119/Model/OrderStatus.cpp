#include "OrderStatus.h"

const char* ToString(OrderStatus status)
{
    switch (status)
    {
    case OrderStatus::RESERVED:  return "RESERVED";
    case OrderStatus::REJECTED:  return "REJECTED";
    case OrderStatus::PRODUCING: return "PRODUCING";
    case OrderStatus::CONFIRMED: return "CONFIRMED";
    case OrderStatus::RELEASE:   return "RELEASE";
    }
    return "UNKNOWN";
}

OrderStatus OrderStatusFromString(const std::string& text)
{
    if (text == "RESERVED")  return OrderStatus::RESERVED;
    if (text == "REJECTED")  return OrderStatus::REJECTED;
    if (text == "PRODUCING") return OrderStatus::PRODUCING;
    if (text == "CONFIRMED") return OrderStatus::CONFIRMED;
    return OrderStatus::RELEASE;
}
