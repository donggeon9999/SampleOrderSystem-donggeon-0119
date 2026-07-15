#pragma once
#include <string>
#include <vector>
#include "../Model/Order.h"

// Order 목록 <-> JSON 문자열 변환을 위한 최소 유틸리티.
// 외부 라이브러리 없이, 고정된 스키마(orderId/sampleId/customerName/quantity/status/orderedAt)만 처리한다.
namespace OrderJsonUtil
{
    std::string Serialize(const std::vector<Order>& orders);

    // 파싱에 실패하면 예외를 던지지 않고 ok에 false를 설정한 뒤 빈 벡터를 반환한다.
    std::vector<Order> Deserialize(const std::string& jsonText, bool& ok);
}
