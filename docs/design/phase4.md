# Phase 4 설계 — 주문 접수 (RESERVED, 인메모리)

[[../PLAN.md]] Phase 4 범위에 대한 상세 설계. [[phase3.md]]까지 구현한 코드(시료 등록/조회/검색 + JSON 영속성) 위에 얹는다. 아래 "결정이 필요한 사항"은 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- "주문" 메뉴 신설: 시료 ID / 고객명 / 주문 수량을 입력받아 주문 생성 (상태는 항상 `RESERVED`로 시작)
- 생성된 주문을 담는 **인메모리** `OrderRepository` (파일 영속성은 Phase 5)
- "주문" 메뉴 안에 접수된(`RESERVED`) 주문 목록을 조회하는 항목만 구현 (승인/거절 로직·메뉴 항목은 Phase 6~8에서 추가)

**제외 (다음 Phase 이후)**
- 주문 데이터 JSON 영속성 (Phase 5)
- 주문 승인/거절 처리 로직 (Phase 6~8)
- 생산 큐/생산 라인, 출고, 모니터링 (Phase 7 이후)

**변경/신규 파일**
- (신규) `Model/OrderRepository.h` / `.cpp` — 인메모리 주문 저장소
- (수정) `View/ConsoleView.h` / `.cpp` — 메인 메뉴에 `[2] 주문` 추가, 주문 서브메뉴/입출력 헬퍼 추가
- (수정) `Controller/AppController.h` / `.cpp` — 주문 메뉴 처리 로직 추가
- (수정) `main.cpp` — `OrderRepository` 생성 및 `AppController`에 전달
- `.vcxproj` / `.vcxproj.filters`에 `OrderRepository.h`/`.cpp` 등록 필요 (`Order.h`/`.cpp`, `OrderStatus.h`/`.cpp`는 Phase 1에서 이미 등록되어 있음 — 확인만 하면 됨)

`Order`/`OrderStatus`는 Phase 1에서 이미 필드명(`orderId`/`sampleId`/`customerName`/`quantity`/`status`/`orderedAt`)까지 확정되어 존재하므로 이번 Phase에서는 **재정의하지 않고 그대로 사용**한다.

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **주문 ID 채번 방식**
   → **채택안**: `Sample`의 `S-001` 방식과 동일하게 `O-001`부터 자동 채번한다 (`OrderRepository` 내부 `nextOrderNumber`, 인메모리이므로 현재는 항상 1부터 시작 — 재시작 후에도 유지하는 로직은 Phase 5에서 파일 로드 시 추가).
   (대안) 사용자가 직접 입력 — PRD/PLAN 어디에도 사용자 입력으로 명시되어 있지 않아 채택하지 않음.

2. **존재하지 않는 시료 ID로 주문 시도할 때 처리**
   → **채택안**: `AppController`가 `sampleRepository.FindById(sampleId)`로 먼저 존재를 확인하고, 없으면 `view.ShowError("존재하지 않는 시료 ID입니다.")`를 띄운 뒤 주문을 생성하지 않는다 (PLAN.md 수동 테스트 시나리오 3번 요구사항).

3. **주문 수량 검증**
   → **채택안**: `quantity <= 0`이면 오류 처리 (`Sample` 등록 시 수치 검증과 동일한 패턴). 재고와 비교하는 검증은 하지 않는다 — 재고 부족 여부 판단은 Phase 6~7(승인 처리)의 책임이며, Phase 4는 접수만 담당한다.

4. **고객명 검증**
   → **채택안**: 빈 문자열이면 오류 처리 (시료명 검증과 동일한 패턴).

5. **"주문 승인/거절" 메뉴의 이번 Phase 노출 범위**
   PLAN.md는 이 메뉴를 "주문 승인/거절"로 부르지만 이번 Phase에서는 목록 조회만 구현한다. CLAUDE.md의 "메인 메뉴에는 실제로 구현된 기능만 노출한다" 원칙에 따라:
   → **채택안**: 메인 메뉴에는 통합된 `[2] 주문`만 추가하고, 그 하위 서브메뉴에서 `[1] 주문 접수`, `[2] 접수된 주문 목록`만 노출한다. "승인"/"거절" 항목은 이번 Phase의 메뉴에 아예 표시하지 않고, 해당 로직이 만들어지는 Phase 6/8에서 서브메뉴 항목으로 추가한다 (Phase 1에서 아직 없는 기능을 메뉴에서 숨긴 것과 동일한 원칙).

> 위 5가지는 특별한 의견이 없으면 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 `Model/OrderRepository` (신규)

Phase 1의 인메모리 `SampleRepository`와 동일한 스타일(생성자에 파일 경로를 받지 않는, 순수 `std::vector` 기반)로 작성하고, Phase 5에서 파일 기반으로 교체될 때 이 public 시그니처는 그대로 유지한다 (`SampleRepository`가 Phase 1→3에서 거친 경로와 동일).

```cpp
// Model/OrderRepository.h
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
    int nextOrderNumber = 1;   // "O-001" 채번용

    std::string GenerateNextId();
};
```

```cpp
// Model/OrderRepository.cpp 구현 스케치
#include "OrderRepository.h"
#include <sstream>
#include <iomanip>

Order& OrderRepository::Add(const std::string& sampleId, const std::string& customerName, int quantity)
{
    orders.emplace_back(GenerateNextId(), sampleId, customerName, quantity);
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

std::string OrderRepository::GenerateNextId()
{
    std::ostringstream oss;
    oss << "O-" << std::setw(3) << std::setfill('0') << nextSampleNumber_placeholder; // 아래 참고
    return oss.str();
}
```

> `GenerateNextId()`는 `SampleRepository::GenerateNextId()`와 동일한 패턴(`"O-" + 3자리 zero-padding` 후 `nextOrderNumber++`)으로 구현한다. 위 스케치의 `nextSampleNumber_placeholder`는 오타 방지용 표기이며 실제로는 `nextOrderNumber`를 사용하고 호출 후 증가시킨다.

`FindByStatus`는 조회 전용이므로 `SampleRepository::FindByNameKeyword`와 동일하게 `const Order*`만 반환한다.

### 3.2 `View/ConsoleView` 변경

```cpp
// 기존 시료 관리 관련 선언은 그대로 유지, 아래를 추가

// 메인 메뉴 (수정: [2] 주문 추가)
void ShowMainMenu();   // [1] 시료 관리   [2] 주문   [0] 종료

// 주문 서브 메뉴
void ShowOrderMenu();          // [1] 주문 접수   [2] 접수된 주문 목록   [0] 뒤로
int ReadOrderMenuChoice();

// 주문 접수 입력
std::string PromptSampleIdForOrder();
std::string PromptCustomerName();
int PromptOrderQuantity();

// 결과 출력
void ShowOrderCreated(const Order& order);
void ShowOrderList(const std::vector<const Order*>& orders); // 접수된(RESERVED) 주문 목록 표 출력

private:
    // 기존 PrintSampleTableHeader/PrintSampleRow와 대칭되는 주문 표 출력 헬퍼
    void PrintOrderTableHeader();
    void PrintOrderRow(const Order& order);
```

- `ShowMainMenu()`는 기존 구현에 `[2] 주문` 한 줄만 추가한다.
- `Order.h`를 include해야 하므로 `#include "../Model/Order.h"`를 `ConsoleView.h`에 추가한다.
- 주문 목록 표 포맷은 시료 목록과 동일한 스타일(헤더+행)을 유지하되 컬럼은 `orderId | sampleId | customerName | quantity | status | orderedAt`로 구성한다.

### 3.3 `Controller/AppController` 변경

```cpp
// AppController.h
#pragma once
#include "../Model/SampleRepository.h"
#include "../Model/OrderRepository.h"
#include "../View/ConsoleView.h"

class AppController
{
public:
    AppController(SampleRepository& sampleRepository, OrderRepository& orderRepository, ConsoleView& view);

    void Run();

private:
    void HandleSampleMenu();
    void HandleRegisterSample();
    void HandleListSample();
    void HandleSearchSample();

    void HandleOrderMenu();
    void HandleCreateOrder();
    void HandleListReservedOrders();

    SampleRepository& sampleRepository;
    OrderRepository& orderRepository;
    ConsoleView& view;
};
```

```cpp
// AppController.cpp 핵심 부분

void AppController::Run()
{
    while (true)
    {
        view.ShowMainMenu();
        int choice = view.ReadMenuChoice();

        if (choice == 1)      { HandleSampleMenu(); }
        else if (choice == 2) { HandleOrderMenu(); }
        else if (choice == 0) { break; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleOrderMenu()
{
    while (true)
    {
        view.ShowOrderMenu();
        int choice = view.ReadOrderMenuChoice();

        if (choice == 1)      { HandleCreateOrder(); }
        else if (choice == 2) { HandleListReservedOrders(); }
        else if (choice == 0) { return; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleCreateOrder()
{
    std::string sampleId = view.PromptSampleIdForOrder();
    Sample* sample = sampleRepository.FindById(sampleId);
    if (!sample)
    {
        view.ShowError("존재하지 않는 시료 ID입니다.");
        return;
    }

    std::string customerName = view.PromptCustomerName();
    if (customerName.empty())
    {
        view.ShowError("고객명은 비어 있을 수 없습니다.");
        return;
    }

    int quantity = view.PromptOrderQuantity();
    if (quantity <= 0)
    {
        view.ShowError("주문 수량은 0보다 커야 합니다.");
        return;
    }

    Order& order = orderRepository.Add(sampleId, customerName, quantity);
    view.ShowOrderCreated(order);
}

void AppController::HandleListReservedOrders()
{
    auto reserved = orderRepository.FindByStatus(OrderStatus::RESERVED);
    view.ShowOrderList(reserved);
}
```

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
    OrderRepository orderRepository;   // 인메모리 (Phase 5에서 파일 경로 인자 추가 예정)
    ConsoleView view;
    AppController controller(sampleRepository, orderRepository, view);

    controller.Run();

    return 0;
}
```

## 4. 예상 콘솔 화면 (예시)

```
=====================================
 반도체 시료 생산주문관리 시스템
=====================================
[1] 시료 관리
[2] 주문
[0] 종료
선택 > 2

[주문]
[1] 주문 접수   [2] 접수된 주문 목록   [0] 뒤로
선택 > 1

시료 ID > S-001
고객명 > 팹리스 A사
주문 수량 > 20

주문 접수 완료. 주문ID: O-001, 상태: RESERVED

선택 > 2

접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-001    S-001    팹리스 A사   20     RESERVED    2026-07-15 10:00:00

선택 > 1
시료 ID > S-999
존재하지 않는 시료 ID입니다.
```

## 5. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 4 항목 확장)

- [ ] 빌드 성공 (`.vcxproj`에 `Model/OrderRepository.h`/`.cpp` 등록 확인)
- [ ] 메인 메뉴에 `[1] 시료 관리`, `[2] 주문`, `[0] 종료`가 보인다 (아직 없는 모니터링/생산라인/출고는 노출되지 않는다)
- [ ] Phase 3에서 등록해 둔 시료 ID로 주문 접수 (고객명/수량 입력) → 성공 메시지와 자동 채번된 주문ID(`O-001`)가 표시된다
- [ ] "접수된 주문 목록"에 방금 만든 주문이 `RESERVED` 상태로 보인다
- [ ] 존재하지 않는 시료 ID로 주문 시도 → "존재하지 않는 시료 ID입니다." 오류가 뜨고 주문이 생성되지 않는다 (목록에도 안 남는다)
- [ ] 주문 수량에 0 또는 음수 입력 시 오류 메시지가 뜨고 프로그램이 죽지 않는다
- [ ] 고객명을 빈 값으로 입력 시 오류 메시지가 뜬다
- [ ] 서로 다른 주문을 2~3건 더 접수 → 목록에 `O-002`, `O-003` 순으로 누적된다
- [ ] "주문" 서브메뉴에 승인/거절 관련 항목이 아직 노출되지 않는다 (Phase 6~8 이전 상태 확인)
- [ ] Phase 1~3의 시료 등록/조회/검색/영속성 기능이 이번 변경으로 깨지지 않았는지 간단히 재확인 (회귀 확인)

> 참고: 이번 Phase는 인메모리이므로 프로그램을 재시작하면 접수된 주문은 초기화된다 — 이는 Phase 4의 정상 동작이며, 재시작 후 유지되는지는 Phase 5에서 확인한다.

## 6. 다음 Phase와의 인터페이스 고려사항

- `OrderRepository`의 public 시그니처(`Add`, `GetAll`, `FindByStatus`)는 Phase 5에서 파일 기반으로 내부 구현이 바뀌어도 그대로 유지한다. Phase 5의 생성자는 `SampleRepository`가 Phase 3에서 채택한 패턴(`explicit OrderRepository(std::filesystem::path filePath)` + `Load()`/`Save()` 분리, ID 채번을 로드된 데이터의 최댓값+1부터 복구)을 동일하게 따른다.
- `FindByStatus(OrderStatus)`는 이번 Phase에서 `RESERVED` 조회에만 쓰이지만, Phase 6~11(승인/생산/출고/모니터링)에서 다른 상태값으로도 재사용될 수 있도록 상태를 매개변수로 받는 형태로 미리 설계했다.
- 승인/거절 로직(Phase 6~8)이 추가될 때 "주문" 서브메뉴에 `[3] 승인/거절 처리` 같은 항목이 새로 생기며, 그 안에서 `RESERVED` 목록 중 하나를 선택해 처리하는 흐름으로 확장될 것을 고려해 `HandleListReservedOrders()`와 목록 표시 로직을 분리해두었다 (선택 로직을 얹기 쉽도록).
