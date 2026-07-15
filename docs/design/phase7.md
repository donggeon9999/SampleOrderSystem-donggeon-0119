# Phase 7 설계 — 주문 승인: 재고 부족 케이스 & 생산 큐 등록

[[../PLAN.md]] Phase 7 범위에 대한 상세 설계. [[phase6.md]]까지 구현한 코드(주문 승인 — 재고 충분 케이스) 위에 얹는다. 아래 "결정이 필요한 사항"은 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- `AppController::HandleApproveOrder()`에서 재고 부족 시 오류만 띄우던 분기(Phase 6, `AppController.cpp:187-191`)를 제거하고, 대신 **주문 상태를 `PRODUCING`으로 전환**한다 (재고는 변경하지 않는다 — `RemoveStock`이 이미 실패해 아무것도 차감하지 않은 상태 그대로 둔다).
- 메인 메뉴에 `[3] 생산 라인` 항목 신설: 현재 `PRODUCING` 상태인 주문을 `orderedAt` 오름차순(FIFO)으로 정렬한 대기 큐 목록만 표시한다 (실제 생산 진행/완료 처리는 Phase 9).
- **생산 큐는 별도 파일로 관리하지 않는다.** `data/orders.json`에 이미 저장된 `PRODUCING` 주문들을 조회 시점마다 `orderedAt` 기준으로 정렬해 큐를 구성한다 — 새 저장소나 스키마 추가 없이 기존 `OrderRepository::FindByStatus(PRODUCING)` 결과를 정렬만 추가한다.

**제외 (다음 Phase 이후)**
- 생산 큐 head의 실제 생산 진행(경과 시간 계산, 완료 판정, 재고 반영, `PRODUCING → CONFIRMED` 전환) — Phase 9
- 주문 거절 — Phase 8
- 출고, 모니터링 — Phase 10 이후

**변경/신규 파일**
- (수정) `Model/OrderRepository.h` / `.cpp` — `FindByStatus`가 반환하는 목록을 큐 용도로 정렬하는 방법 결정 (아래 2번 항목 참고)
- (수정) `View/ConsoleView.h` / `.cpp` — 메인 메뉴에 `[3] 생산 라인` 추가, 생산 큐 출력용 뷰 함수, 재고 부족 시 결과 출력 함수 추가
- (수정) `Controller/AppController.h` / `.cpp` — `HandleApproveOrder()` 분기 교체, `HandleProductionQueue()` 신규
- `.vcxproj`/`.vcxproj.filters` 변경 없음 (신규 파일 없음 — 기존 파일 수정만)

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **FIFO 정렬을 어디서 수행할 것인가**
   현재 `Order`는 `Add()` 시점에 항상 "현재 시각"으로 `orderedAt`이 채번되고, `orders` 벡터는 접수 순서대로 `emplace_back`되며, JSON 저장/로드도 벡터 순서를 그대로 보존한다. 따라서 `FindByStatus(PRODUCING)`이 반환하는 순서는 **이미 사실상 `orderedAt` 오름차순과 동일**하다.
   → **채택안**: 그래도 "큐 순서는 `orderedAt` 오름차순"이라는 규칙을 코드로 명시하기 위해, `OrderRepository`에 전용 메서드 `std::vector<const Order*> GetProductionQueue() const`를 추가한다. 내부적으로 `FindByStatus(OrderStatus::PRODUCING)` 결과를 `GetOrderedAt()` 문자열 기준으로 `std::stable_sort`한 뒤 반환한다. `orderedAt`이 `"YYYY-MM-DD HH:MM:SS"` 포맷이라 문자열 비교가 곧 시간 비교와 같다.
   (대안) `Controller`에서 `FindByStatus` 결과를 받아 매번 직접 정렬 — 정렬 기준(FIFO)이 리포지토리가 아닌 컨트롤러에 노출되어 "큐는 어떻게 구성되는가"라는 지식이 흩어진다. 이번 설계에서는 채택하지 않음 (리포지토리에 캡슐화하는 편이 Phase 9에서 head 판별 로직을 추가할 때도 재사용하기 쉬움).

2. **재고 부족 시 승인 처리 결과 메시지**
   → **채택안**: `ConsoleView::ShowOrderProducing(const Order& order, const Sample& sample)`를 신규 추가해 "재고 부족으로 생산 큐에 등록되었습니다. 주문ID/상태(PRODUCING)/현재 재고/부족분" 형태로 안내한다. `ShowOrderApproved`(재고 충분 케이스)와는 별도 함수로 분리한다 — 두 케이스가 서로 다른 상태 전환(`CONFIRMED` vs `PRODUCING`)을 나타내므로 메시지도 명확히 구분하는 편이 사용자에게 더 명료하다.
   - 부족분 계산은 `order.GetQuantity() - sample.GetStock()`으로 화면 안내에만 사용한다 (Phase 9에서 실 생산량 계산 시 동일 공식을 재사용할 예정이나, 이번 Phase는 표시 목적일 뿐 별도 필드에 저장하지 않는다).

3. **생산 라인 메뉴 구조**
   → **채택안**: 메인 메뉴에 `[3] 생산 라인`을 추가하고, 선택 시 서브메뉴 없이 곧바로 대기 큐 목록을 출력한 뒤 메인 메뉴로 돌아간다 (`시료 조회`처럼 "조회 후 즉시 복귀"하는 패턴). 아직 "생산 라인"에는 대기 큐 목록 조회 하나뿐이므로 `주문`처럼 서브메뉴(`[1] ... [2] ...`)를 만들 필요가 없다고 판단했다. Phase 9에서 "현재 처리 중 항목(경과 시간 등)" 화면이 추가되면 그때 서브메뉴로 확장한다.
   (대안) 처음부터 `[생산 라인]` 서브메뉴를 만들고 `[1] 대기 큐 목록`만 두는 방식 — 항목이 하나뿐인 서브메뉴는 불필요한 단계로 판단해 채택하지 않음.

4. **큐 목록 표시 형식**
   → **채택안**: 기존 `ConsoleView::ShowOrderList`/`PrintOrderTableHeader`/`PrintOrderRow`를 그대로 재사용하되, 헤더 문구만 다른 신규 함수 `ShowProductionQueue(const std::vector<const Order*>& queue)`를 추가해 "생산 대기 큐 (총 N건, FIFO 순)"처럼 큐임을 명시한다. 표 포맷 자체(주문ID/시료ID/고객명/수량/상태/접수시각)는 주문 목록과 동일하게 공유한다 (Phase 2에서 시료 목록/검색 결과가 표 포맷을 공유한 것과 동일한 설계 의도).

> 위 4가지는 특별한 의견이 없으면 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 `Model/OrderRepository` 변경

```cpp
// OrderRepository.h
class OrderRepository
{
public:
    explicit OrderRepository(std::filesystem::path filePath);

    Order& Add(const std::string& sampleId, const std::string& customerName, int quantity);

    const std::vector<Order>& GetAll() const;
    std::vector<const Order*> FindByStatus(OrderStatus status) const;
    Order* FindById(const std::string& orderId);

    // 신규: PRODUCING 주문을 orderedAt 오름차순(FIFO)으로 정렬해 반환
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
```

```cpp
// OrderRepository.cpp에 추가
#include <algorithm>   // 이미 포함되어 있음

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
```

### 3.2 `View/ConsoleView` 변경

```cpp
// ConsoleView.h

// 메인 메뉴 문구 변경: [1] 시료 관리  [2] 주문  [3] 생산 라인  [0] 종료

// 주문 승인 — 재고 부족 결과 출력 (신규)
void ShowOrderProducing(const Order& order, const Sample& sample);

// 생산 라인 (신규)
void ShowProductionQueue(const std::vector<const Order*>& queue);
```

```cpp
// ConsoleView.cpp

void ConsoleView::ShowMainMenu()
{
    std::cout << "\n=====================================\n";
    std::cout << " 반도체 시료 생산주문관리 시스템\n";
    std::cout << "=====================================\n";
    std::cout << "[1] 시료 관리\n";
    std::cout << "[2] 주문\n";
    std::cout << "[3] 생산 라인\n";
    std::cout << "[0] 종료\n";
    std::cout << "선택 > ";
}

void ConsoleView::ShowOrderProducing(const Order& order, const Sample& sample)
{
    int shortage = order.GetQuantity() - sample.GetStock();
    std::cout << "\n재고 부족으로 생산 큐에 등록되었습니다. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus())
        << ", 현재 재고(" << sample.GetId() << "): " << sample.GetStock()
        << ", 부족 수량: " << shortage << "\n";
}

void ConsoleView::ShowProductionQueue(const std::vector<const Order*>& queue)
{
    std::cout << "\n생산 대기 큐 (총 " << queue.size() << "건, FIFO 순)\n";
    if (queue.empty())
    {
        std::cout << "대기 중인 생산 큐가 없습니다.\n";
        return;
    }
    PrintOrderTableHeader();
    for (const auto* order : queue)
    {
        PrintOrderRow(*order);
    }
}
```

### 3.3 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleProductionQueue();
```

```cpp
// AppController.cpp

void AppController::Run()
{
    while (true)
    {
        view.ShowMainMenu();
        int choice = view.ReadMenuChoice();

        if (choice == 1)      { HandleSampleMenu(); }
        else if (choice == 2) { HandleOrderMenu(); }
        else if (choice == 3) { HandleProductionQueue(); }
        else if (choice == 0) { break; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleProductionQueue()
{
    auto queue = orderRepository.GetProductionQueue();
    view.ShowProductionQueue(queue);
}

void AppController::HandleApproveOrder()
{
    HandleListReservedOrders();

    std::string orderId = view.PromptOrderIdToApprove();
    Order* order = orderRepository.FindById(orderId);
    if (!order || order->GetStatus() != OrderStatus::RESERVED)
    {
        view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.");
        return;
    }

    Sample* sample = sampleRepository.FindById(order->GetSampleId());
    if (!sample)
    {
        view.ShowError("주문에 연결된 시료를 찾을 수 없습니다.");
        return;
    }

    if (!sample->RemoveStock(order->GetQuantity()))
    {
        // Phase 6: 여기서 오류만 띄우고 종료했음.
        // Phase 7: PRODUCING으로 전환하고 생산 큐(FIFO)에 편입시킨다 (재고는 변경하지 않는다).
        order->SetStatus(OrderStatus::PRODUCING);
        orderRepository.Save();
        view.ShowOrderProducing(*order, *sample);
        return;
    }

    sampleRepository.Save();
    order->SetStatus(OrderStatus::CONFIRMED);
    orderRepository.Save();

    view.ShowOrderApproved(*order, *sample);
}
```

`HandleListReservedOrders()`는 이전 Phase 그대로 재사용한다 (변경 없음).

## 4. 예상 콘솔 화면 (예시)

```
=====================================
 반도체 시료 생산주문관리 시스템
=====================================
[1] 시료 관리
[2] 주문
[3] 생산 라인
[0] 종료
선택 > 2

[주문]
[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [0] 뒤로
선택 > 3

접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-002    S-001    팹리스 B사   50     RESERVED    2026-07-15 11:00:00

승인할 주문ID > O-002

재고 부족으로 생산 큐에 등록되었습니다. 주문ID: O-002, 상태: PRODUCING, 현재 재고(S-001): 5, 부족 수량: 45

선택 > 0
선택 > 3

생산 대기 큐 (총 2건, FIFO 순)
주문ID   시료ID   고객명       수량   상태        접수시각
O-002    S-001    팹리스 B사   50     PRODUCING   2026-07-15 11:00:00
O-003    S-002    팹리스 C사   30     PRODUCING   2026-07-15 11:05:00
```

## 5. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 7 항목 확장)

- [ ] 빌드 성공
- [ ] 재고보다 많은 수량으로 주문 접수(예: 재고 5, 주문 50) 후 "주문 승인" 실행 → "재고 부족으로 생산 큐에 등록되었습니다" 안내와 함께 상태가 `PRODUCING`으로 바뀐다
- [ ] "시료 목록"에서 해당 시료의 재고가 변경되지 않았는지 확인 (재고 부족 시 차감하지 않음)
- [ ] 메인 메뉴 `[3] 생산 라인` 선택 시 방금 승인한 주문이 대기 큐 목록에 나타나는지 확인
- [ ] 재고 부족 주문을 2건 이상 연속으로 접수·승인해 생산 라인 목록에 접수 순서(FIFO, `orderedAt` 오름차순)대로 나열되는지 확인
- [ ] 생산 큐에 등록된 주문 승인 후 프로그램을 종료했다가 재실행 → "생산 라인" 메뉴의 대기 큐 순서가 종료 전과 동일하게 유지되는지 확인 (`orders.json`만으로 큐 복원)
- [ ] Phase 6의 "재고 충분 케이스"(즉시 `CONFIRMED` 전환)가 이번 변경으로 깨지지 않았는지 재확인 (회귀 확인)
- [ ] Phase 1~6의 시료/주문 등록·조회·검색·영속성·승인 기능이 이번 변경으로 깨지지 않았는지 간단히 재확인 (회귀 확인)

## 6. 다음 Phase와의 인터페이스 고려사항

- `OrderRepository::GetProductionQueue()`는 Phase 9(생산 라인 처리, FIFO)에서 그대로 재사용된다. Phase 9는 이 큐의 **첫 번째(head) 항목**에 대해서만 생산 시작 시각을 기록하고 경과 시간을 판정하는 로직을 얹게 되므로, 정렬 기준(`orderedAt` 오름차순)을 이번 Phase에서 리포지토리에 캡슐화해 둔 것이 그대로 재사용된다.
- Phase 9에서는 "생산 시작 시각"을 어딘가에 영속화해야 하는데(`Order`에 필드 추가 여부는 `docs/design/phase9.md`에서 확정), 이번 Phase에서는 `Order` 스키마를 변경하지 않는다 — head가 바뀔 때마다 "그 시점의 실제 시각"을 새로 기록해야 하므로 단순히 `orderedAt`을 재활용할 수 없기 때문이다.
- `ShowOrderProducing`에서 화면에만 표시했던 "부족 수량" 계산(`quantity - stock`)은 Phase 9의 실 생산량 계산식(`ceil(부족분 / yieldRate)`)에서 "부족분"으로 그대로 재사용될 예정이다.
- 메인 메뉴 `[3] 생산 라인`은 Phase 9에서 서브메뉴로 확장되며(예: `[1] 대기 큐 목록  [2] 현재 처리 중`), 이번 Phase의 `HandleProductionQueue()`는 그 서브메뉴의 한 항목으로 흡수될 것이다.
