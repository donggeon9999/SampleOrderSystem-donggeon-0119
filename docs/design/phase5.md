# Phase 5 설계 — 주문 데이터 JSON 영속성

[[../PLAN.md]] Phase 5 범위에 대한 상세 설계. [[phase4.md]]까지 구현한 코드(주문 접수, 인메모리 `OrderRepository`) 위에 얹는다. 아래 "결정이 필요한 사항"은 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- `Util/SampleJsonUtil`과 동일한 패턴으로 `Util/OrderJsonUtil`을 신규 작성해 `data/orders.json`과 연동
- Phase 4의 인메모리 `OrderRepository`를 파일 기반으로 교체 (등록 시 즉시 저장, 시작 시 로드)
- 파일에서 불러온 주문의 `status`/`orderedAt`을 원래 값 그대로 복원하기 위해 `Order` 클래스에 재구성용 생성자를 추가

**제외 (다음 Phase 이후)**
- 주문 승인/거절 처리 로직 (Phase 6~8)
- Phase 9(생산 라인 real-time 처리)를 위한 "생산 시작 시각" 등 스키마 확장 — `docs/PLAN.md` Phase 5 절에 명시된 대로 이번 Phase는 기존 필드(`orderId`/`sampleId`/`customerName`/`quantity`/`status`/`orderedAt`)만 다룬다.

**변경/신규 파일**
- (신규) `Util/OrderJsonUtil.h` / `.cpp` — Order 목록 ↔ JSON 문자열 변환
- (수정) `Model/Order.h` / `.cpp` — 저장된 데이터로부터 상태/접수시각을 그대로 복원하는 생성자 추가
- (수정) `Model/OrderRepository.h` / `.cpp` — 파일 로드/저장 추가, public 시그니처(`Add`, `GetAll`, `FindByStatus`)는 유지
- (수정) `main.cpp` — `OrderRepository`에 `data/orders.json` 경로 전달
- `.vcxproj` / `.vcxproj.filters`에 `Util/OrderJsonUtil.h`/`.cpp` 등록 필요

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **`Order` 재구성 생성자 추가 방식**
   현재 `Order(orderId, sampleId, customerName, quantity)` 생성자는 항상 `status = RESERVED`, `orderedAt = 현재시각`으로 초기화한다. JSON 파일에서 불러올 때는 저장되어 있던 `status`/`orderedAt`을 그대로 복원해야 하므로 이 생성자만으로는 불가능하다.
   → **채택안**: `Order`에 6-인자 생성자 `Order(orderId, sampleId, customerName, quantity, status, orderedAt)`를 오버로드로 추가한다. 기존 4-인자 생성자(신규 주문 접수용, 항상 `RESERVED`+현재시각)는 그대로 두고, 이 6-인자 생성자는 **JSON 로드(재구성) 전용**으로만 사용한다.
   (대안) `SetOrderedAt()` setter를 추가해 기본 생성 후 값을 덮어쓰는 방식 — 생성자 오버로드가 불변식(생성 시점에 완전한 객체)을 더 명확히 드러내므로 채택하지 않음.

2. **주문 ID 자동 채번 복구**
   → **채택안**: `SampleRepository::RecoverNextSampleNumberFromLoadedData()`와 동일한 패턴으로, 로드된 주문들의 ID(`O-001`, `O-002`, …)에서 최댓값을 찾아 `nextOrderNumber`를 그 다음 값으로 설정한다.

3. **데이터 파일 손상/부재 시 처리**
   → **채택안**: Phase 3의 `SampleRepository`와 완전히 동일한 정책을 따른다.
   - 파일이 없으면(최초 실행) 오류 없이 빈 목록으로 시작, 첫 주문 접수 시 파일 생성
   - JSON 형식이 깨져 있으면 콘솔 경고(`"[경고] orders.json을 읽는 중 문제가 발생해 빈 목록으로 시작합니다."`) 후 빈 목록으로 진행 (이 상태에서 주문을 접수하면 손상된 원본이 덮어써짐 — Phase 3와 동일하게 백업/복구는 다루지 않음)

4. **`OrderRepository` 생성자 시그니처 변경**
   → **채택안**: 기존 인자 없는 생성자를 제거하고 `SampleRepository`와 동일한 패턴인 `explicit OrderRepository(std::filesystem::path filePath)`로 교체한다. `main.cpp`에서 `dataDir / "orders.json"`을 전달한다.

5. **저장 시점**
   → **채택안**: `Add()` 직후 즉시 `Save()` 호출 (Phase 3 `SampleRepository::Add()`와 동일한 "즉시 저장" 전략). 아직 승인/거절/생산 로직이 없으므로 상태 변경으로 인한 추가 저장 시점은 이번 Phase에서는 발생하지 않는다.

> 위 5가지는 특별한 의견이 없으면 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 `Model/Order` 변경 (재구성 생성자 추가)

```cpp
// Model/Order.h
#pragma once
#include <string>
#include "OrderStatus.h"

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
```

```cpp
// Order.cpp에 추가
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
```

기존 4-인자 생성자와 나머지 getter/setter는 변경하지 않는다.

### 3.2 `Util/OrderJsonUtil` (신규)

`SampleJsonUtil`과 동일한 스타일(외부 라이브러리 없는 최소 수제 파서/직렬화기, 고정 스키마)로 작성한다.

```cpp
// Util/OrderJsonUtil.h
#pragma once
#include <string>
#include <vector>
#include "../Model/Order.h"

namespace OrderJsonUtil
{
    std::string Serialize(const std::vector<Order>& orders);

    // 파싱 실패 시 예외를 던지지 않고 ok=false와 빈 벡터를 반환한다.
    std::vector<Order> Deserialize(const std::string& jsonText, bool& ok);
}
```

**JSON 스키마 (고정)**

```json
[
  {
    "orderId": "O-001",
    "sampleId": "S-001",
    "customerName": "팹리스 A사",
    "quantity": 20,
    "status": "RESERVED",
    "orderedAt": "2026-07-15 10:00:00"
  }
]
```

- 필드명은 CLAUDE.md 확정 규칙(`orderId`/`sampleId`/`customerName`/`quantity`/`status`/`orderedAt`)을 그대로 사용한다.
- `status`는 문자열로 저장하고, `OrderStatus.h`에 이미 있는 `ToString`/`OrderStatusFromString`을 그대로 재사용한다 (별도 변환 로직을 새로 만들지 않는다).
- `Serialize`는 `SampleJsonUtil::Serialize`와 동일하게 각 `Order`의 getter를 읽어 스키마대로 문자열을 생성하고, `customerName`에 포함될 수 있는 `"`, `\`만 최소 이스케이프한다.
- `Deserialize`는 `SampleJsonUtil::Deserialize`/`ParseSampleObject`와 동일한 구조의 손수 파서(`ParseOrderObject`)로 구현하되, 필드 6개(`orderId`/`sampleId`/`customerName`/`quantity`/`status`/`orderedAt`)를 모두 `std::optional`로 받아 하나라도 누락되면 실패 처리한다. 복원 시 위에서 추가한 `Order`의 6-인자(재구성) 생성자를 사용한다.

### 3.3 `Model/OrderRepository` 변경

```cpp
// Model/OrderRepository.h
#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include "Order.h"

class OrderRepository
{
public:
    explicit OrderRepository(std::filesystem::path filePath);

    Order& Add(const std::string& sampleId, const std::string& customerName, int quantity);

    const std::vector<Order>& GetAll() const;
    std::vector<const Order*> FindByStatus(OrderStatus status) const;

private:
    std::filesystem::path filePath;
    std::vector<Order> orders;
    int nextOrderNumber = 1;

    std::string GenerateNextId();
    void Load();
    void Save() const;
    void RecoverNextOrderNumberFromLoadedData();
};
```

```cpp
// OrderRepository.cpp 구현 스케치 (SampleRepository.cpp와 대칭)
#include "OrderRepository.h"
#include "../Util/OrderJsonUtil.h"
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
```

`Add`, `GetAll`, `FindByStatus`의 시그니처는 Phase 4와 동일하게 유지되므로 `AppController`/`ConsoleView`는 **수정하지 않는다.**

### 3.4 `main.cpp` 변경

```cpp
#include "Model/SampleRepository.h"
#include "Model/OrderRepository.h"
#include "Util/DataPathResolver.h"
#include "View/ConsoleView.h"
#include "Controller/AppController.h"

int main()
{
    std::filesystem::path dataDir = DataPathResolver::ResolveDataDirectory();
    SampleRepository sampleRepository(dataDir / "samples.json");
    OrderRepository orderRepository(dataDir / "orders.json");
    ConsoleView view;
    AppController controller(sampleRepository, orderRepository, view);

    controller.Run();

    return 0;
}
```

## 4. 예상 동작 (예시)

```
(최초 실행, data/orders.json 없음)
[2] 주문 → [1] 주문 접수 → 시료ID S-001 / 고객명 팹리스 A사 / 수량 20
주문 접수 완료. 주문ID: O-001, 상태: RESERVED
→ <repo root>/data/orders.json 파일이 새로 생성됨

(프로그램 종료 후 재실행)
[2] 주문 → [2] 접수된 주문 목록
접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-001    S-001    팹리스 A사   20     RESERVED    2026-07-15 10:00:00   ← 재시작 후에도 원래 접수시각 그대로 유지

→ [1] 주문 접수 → 추가 주문
주문 접수 완료. 주문ID: O-002, ...   ← 재시작 후에도 O-002로 이어서 채번됨 (O-001 재사용 안 됨)
```

## 5. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 5 항목 확장)

- [ ] 빌드 성공 (`.vcxproj`에 `Util/OrderJsonUtil.h`/`.cpp` 등록 확인)
- [ ] 주문 1~2건 접수 후 프로그램 종료 → 저장소 루트의 `data/orders.json`이 생성되고, 위 4장 스키마대로 내용이 저장되어 있는지 텍스트 에디터로 확인
- [ ] 프로그램 재실행 후 "접수된 주문 목록"에서 종료 전 주문이 그대로 보이는지 확인 (상태 `RESERVED`, 접수시각도 원래 값 그대로)
- [ ] 재실행 후 새 주문을 추가 접수 → 주문ID가 이전 최대값 다음 번호로 이어지는지 확인 (예: 기존 `O-002`까지 있었다면 새 주문은 `O-003`)
- [ ] `data/orders.json` 파일 내용을 의도적으로 깨뜨린 뒤(예: 괄호 하나 삭제) 재실행 → 경고 메시지가 뜨고 빈 목록으로 정상 기동하는지 확인 (크래시 없음)
- [ ] Phase 4의 주문 접수 시 검증(존재하지 않는 시료 ID, 수량 0 이하, 빈 고객명)이 파일 기반으로 바뀐 뒤에도 동일하게 동작하는지 확인 (회귀 없음)
- [ ] Phase 1~3의 시료 등록/조회/검색/영속성 기능이 이번 변경으로 깨지지 않았는지 간단히 재확인 (회귀 확인)

## 6. 다음 Phase와의 인터페이스 고려사항

- `OrderRepository`의 public 시그니처(`Add`, `GetAll`, `FindByStatus`)는 이번 Phase에서도 유지되므로, Phase 6~8(승인/거절)에서 상태를 변경하는 메서드(예: 승인/거절 처리 후 `Save()` 재호출)가 추가될 때도 기존 `Controller` 로직은 크게 바뀌지 않는다.
- Phase 6~8에서 주문 상태를 변경(`RESERVED → CONFIRMED/PRODUCING/REJECTED`)한 뒤에는 **반드시 `Save()`를 다시 호출**해 파일에 반영해야 한다는 점을 다음 Phase 설계에서 명시할 필요가 있다 — 이번 Phase의 `Add()` 즉시-저장 패턴과 동일한 원칙을 상태 변경에도 적용한다.
- Phase 9(생산 라인 real-time 처리)에서 "생산 시작 시각" 등 스키마가 확장될 때, `OrderJsonUtil`의 파싱 로직은 새 필드를 옵션 취급(없으면 기본값)하도록 확장해야 하며, 이번 Phase의 6개 필수 필드 파싱 로직이 그 토대가 된다.
- `Order`의 6-인자 재구성 생성자는 Phase 9에서 생산 시작 시각 등 필드가 추가될 때 시그니처가 다시 늘어날 수 있음을 염두에 둔다 (그때 가서 확정).
