# Phase 6 설계 — 주문 승인: 재고 충분 케이스

[[../PLAN.md]] Phase 6 범위에 대한 상세 설계. [[phase5.md]]까지 구현한 코드(주문 접수 + JSON 영속성) 위에 얹는다. 아래 "결정이 필요한 사항"은 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- "주문" 메뉴에 `[3] 주문 승인` 항목 신설: `RESERVED` 주문 중 하나를 지정해 승인 처리
- 승인 시 **재고가 주문 수량 이상인 경우**: 재고를 주문 수량만큼 차감하고 주문 상태를 `CONFIRMED`로 전환, 두 변경사항 모두 즉시 파일에 저장
- 승인 시 **재고가 부족한 경우**: 이번 Phase에서는 아직 생산 큐(Phase 7)가 없으므로, 오류 메시지를 띄우고 주문은 `RESERVED` 상태로 그대로 둔다 (상태/재고 변경 없음)

**제외 (다음 Phase 이후)**
- 재고 부족 시 `PRODUCING` 전환 및 생산 큐 등록 (Phase 7)
- 주문 거절 (Phase 8)
- 생산 라인 처리, 출고, 모니터링 (Phase 9 이후)

**변경/신규 파일**
- (수정) `Model/OrderRepository.h` / `.cpp` — `FindById(orderId)` 추가, `Save()`를 public으로 노출
- (수정) `Model/SampleRepository.h` / `.cpp` — `Save()`를 public으로 노출 (재고 차감 후 즉시 저장하기 위함)
- (수정) `View/ConsoleView.h` / `.cpp` — 승인 대상 주문ID 입력, 승인 결과 출력 추가
- (수정) `Controller/AppController.h` / `.cpp` — `HandleApproveOrder()` 추가
- `.vcxproj`/`.vcxproj.filters` 변경은 없음 (신규 파일 없음)

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **재고 차감/상태 변경 후 저장(Save) 방식**
   현재 `SampleRepository::Save()`/`OrderRepository::Save()`는 각각 `Add()` 내부에서만 호출되는 `private` 메서드다. 승인 처리는 이미 존재하는 `Sample`/`Order` 객체를 **외부에서 직접 변경**(`FindById`로 얻은 포인터를 통해 `RemoveStock()`, `SetStatus()` 호출)한 뒤 저장해야 한다.
   → **채택안**: 두 `Save()`를 `public`으로 옮긴다. `FindById`가 원래 "재고 차감/상태 변경용으로 포인터를 반환한다"는 의도로 설계되어 있었으므로(Phase 1/CLAUDE.md 참고), `Controller`가 포인터로 값을 바꾼 뒤 명시적으로 `Save()`를 호출하는 것이 가장 단순하고 기존 설계와 일관된다.
   (대안) `SampleRepository::DeductStock(id, amount)`, `OrderRepository::UpdateStatus(orderId, status)`처럼 "변경+저장"을 캡슐화한 전용 메서드를 추가 — 저장을 깜빡할 위험은 줄지만, 두 리포지토리에 걸친 승인 로직(재고 확인 → 차감 → 상태 전환)을 어차피 `Controller`가 조율해야 하므로 이번 Phase에서는 과설계로 판단해 채택하지 않음.

2. **승인 대상 주문 지정 방식**
   → **채택안**: 먼저 `RESERVED` 주문 목록을 보여준 뒤(기존 `HandleListReservedOrders()`와 동일한 화면), 사용자가 승인할 **주문ID를 타이핑으로 직접 입력**한다 (`PromptSampleIdForOrder()`가 시료ID를 타이핑받는 것과 동일한 패턴 — 번호 선택 방식이 아니라 ID 직접 입력).

3. **재고 부족 시 처리**
   → **채택안**: `Sample::RemoveStock(quantity)`가 이미 `false`를 반환하며 재고를 변경하지 않는 것을 그대로 활용한다. `false`가 반환되면 `view.ShowError("재고가 부족합니다. 생산 큐 등록 기능은 Phase 7에서 지원됩니다.")`를 띄우고 주문 상태는 `RESERVED`로 유지한 채 함수를 종료한다 (재고/주문 모두 변경 없음, 저장도 하지 않음).

4. **이미 처리된 주문(= `RESERVED`가 아닌 주문)을 승인 시도할 때**
   → **채택안**: `orderRepository.FindById(orderId)`로 찾은 주문의 상태가 `RESERVED`가 아니면 `view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.")`를 띄우고 종료한다. (주문 ID 자체가 없는 경우와 메시지를 통합 — 사용자 입장에서 둘 다 "지금 승인할 수 없는 주문"이라는 점은 동일하기 때문)

5. **시료를 찾을 수 없는 경우**
   현재 시료 삭제 기능이 없으므로 주문 생성 시 존재를 확인한 시료가 승인 시점에 사라져 있을 수는 없다. 그래도 방어적으로,
   → **채택안**: `sampleRepository.FindById(order->GetSampleId())`가 `nullptr`이면 `view.ShowError("주문에 연결된 시료를 찾을 수 없습니다.")`를 띄우고 종료한다 (이론상 도달하지 않는 방어 코드).

> 위 5가지는 특별한 의견이 없으면 채택안대로 진행합니다.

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
    Order* FindById(const std::string& orderId);   // 신규: 승인/거절 시 상태 변경용

    void Save() const;   // 신규: private -> public 이동 (상태 변경 후 Controller가 직접 호출)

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
// OrderRepository.cpp에 추가 (SampleRepository::FindById와 동일한 패턴)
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
```

### 3.2 `Model/SampleRepository` 변경

`Save()`만 `private` → `public`으로 이동한다 (본문 구현은 변경 없음).

```cpp
// SampleRepository.h
public:
    explicit SampleRepository(std::filesystem::path filePath);
    Sample& Add(const std::string& name, double avgProductionTimeMin, double yieldRate);
    const std::vector<Sample>& GetAll() const;
    Sample* FindById(const std::string& id);
    std::vector<const Sample*> FindByNameKeyword(const std::string& keyword) const;
    void Save() const;   // 신규 공개: 재고 변경 후 Controller가 직접 호출

private:
    ...
    void Load();
    void RecoverNextSampleNumberFromLoadedData();
```

### 3.3 `View/ConsoleView` 변경

```cpp
// 주문 서브 메뉴 (수정: [3] 주문 승인 추가)
void ShowOrderMenu();   // [1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [0] 뒤로

// 승인 입력
std::string PromptOrderIdToApprove();

// 승인 결과 출력
void ShowOrderApproved(const Order& order, const Sample& sample);
```

```cpp
// ConsoleView.cpp
void ConsoleView::ShowOrderMenu()
{
    std::cout << "\n[주문]\n";
    std::cout << "[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [0] 뒤로\n";
    std::cout << "선택 > ";
}

std::string ConsoleView::PromptOrderIdToApprove()
{
    std::cout << "승인할 주문ID > ";
    std::string orderId;
    std::getline(std::cin, orderId);
    return orderId;
}

void ConsoleView::ShowOrderApproved(const Order& order, const Sample& sample)
{
    std::cout << "\n주문 승인 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus())
        << ", 차감된 재고: " << order.GetQuantity()
        << ", 남은 재고(" << sample.GetId() << "): " << sample.GetStock() << "\n";
}
```

### 3.4 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleApproveOrder();
```

```cpp
// AppController.cpp

void AppController::HandleOrderMenu()
{
    while (true)
    {
        view.ShowOrderMenu();
        int choice = view.ReadOrderMenuChoice();

        if (choice == 1)      { HandleCreateOrder(); }
        else if (choice == 2) { HandleListReservedOrders(); }
        else if (choice == 3) { HandleApproveOrder(); }
        else if (choice == 0) { return; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleApproveOrder()
{
    HandleListReservedOrders();   // 승인 전 현재 RESERVED 목록을 먼저 보여준다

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
        view.ShowError("재고가 부족합니다. 생산 큐 등록 기능은 Phase 7에서 지원됩니다.");
        return;
    }

    sampleRepository.Save();
    order->SetStatus(OrderStatus::CONFIRMED);
    orderRepository.Save();

    view.ShowOrderApproved(*order, *sample);
}
```

`HandleListReservedOrders()`는 Phase 4에서 만든 그대로 재사용한다 (변경 없음).

## 4. 예상 콘솔 화면 (예시)

```
[주문]
[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [0] 뒤로
선택 > 3

접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-001    S-001    팹리스 A사   10     RESERVED    2026-07-15 10:00:00

승인할 주문ID > O-001

주문 승인 완료. 주문ID: O-001, 상태: CONFIRMED, 차감된 재고: 10, 남은 재고(S-001): 90

(재고가 부족한 주문을 승인 시도할 경우)
승인할 주문ID > O-002
[오류] 재고가 부족합니다. 생산 큐 등록 기능은 Phase 7에서 지원됩니다.

(이미 CONFIRMED된 주문을 다시 승인 시도할 경우)
승인할 주문ID > O-001
[오류] 이미 처리되었거나 존재하지 않는 주문입니다.
```

## 5. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 6 항목 확장)

- [ ] 빌드 성공
- [ ] 재고가 충분한 시료(예: 재고 100)로 주문 접수(수량 10) 후 "주문 승인" 실행 → 승인 완료 메시지에 `CONFIRMED`, 차감 재고 10, 남은 재고 90이 표시된다
- [ ] "시료 목록"에서 실제로 재고가 90으로 줄어든 것을 확인한다
- [ ] "접수된 주문 목록"(RESERVED만 표시)에서 방금 승인한 주문이 더 이상 보이지 않는다 (상태가 `CONFIRMED`로 바뀌었으므로)
- [ ] 프로그램을 재시작해도 재고 차감(90)과 주문 상태(`CONFIRMED`)가 그대로 유지되는지 확인 (영속성 회귀)
- [ ] 재고보다 많은 수량으로 주문을 접수한 뒤 승인 시도 → "재고가 부족합니다..." 오류가 뜨고, 재고/주문 상태 모두 변경되지 않는지 확인 (시료 목록·주문 목록으로 검증)
- [ ] 이미 승인된 주문(`CONFIRMED`)의 주문ID로 다시 승인 시도 → "이미 처리되었거나 존재하지 않는 주문입니다." 오류가 뜬다
- [ ] 존재하지 않는 주문ID로 승인 시도 → 동일한 오류 메시지가 뜬다
- [ ] Phase 1~5의 시료 등록/조회/검색/영속성, 주문 접수/조회/영속성 기능이 이번 변경으로 깨지지 않았는지 간단히 재확인 (회귀 확인)

## 6. 다음 Phase와의 인터페이스 고려사항

- `OrderRepository::FindById`, 공개된 `Save()`는 Phase 7(재고 부족 → `PRODUCING` 전환)과 Phase 8(거절 → `REJECTED` 전환)에서 동일하게 재사용된다. Phase 7~8의 `Controller` 로직은 이번 Phase의 `HandleApproveOrder()`와 유사한 구조(주문 조회 → 상태 검증 → 도메인 규칙 적용 → 상태 전환 → 저장)를 따르게 될 것이다.
- 이번 Phase에서 재고 부족 시 단순히 오류 메시지만 띄우고 끝냈던 분기는, Phase 7에서 "생산 큐(FIFO)에 등록하고 상태를 `PRODUCING`으로 전환"하는 로직으로 **교체**된다 (에러 메시지 제거하고 실제 처리로 대체). 이 부분은 Phase 7 설계 시 `docs/design/phase6.md`의 3.4절 코드를 기준으로 diff 형태로 반영할 예정이다.
- `SampleRepository::Save()`를 public으로 연 것은 Phase 9(생산 완료 시 재고 반영)에서도 동일하게 재사용된다.
