#pragma once
#include <string>

enum class OrderStatus
{
    RESERVED,
    REJECTED,
    PRODUCING,
    CONFIRMED,
    RELEASE
};

const char* ToString(OrderStatus status);
OrderStatus OrderStatusFromString(const std::string& text);
