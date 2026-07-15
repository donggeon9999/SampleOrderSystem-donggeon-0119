# Phase 12 설계 — 모니터링: 재고량 확인

[[../PLAN.md]] Phase 12 범위에 대한 상세 설계. [[phase11.md]]까지 구현한 코드(모니터링 — 주문량 확인) 위에 얹는다.

## 1. 범위 확인

**포함**
- "모니터링" 서브메뉴에 `[2] 재고량 확인` 추가 (Phase 11에서 예고한 확장).
- 시료별로 **재고 수량**과 **대기 수량**(`RESERVED + CONFIRMED + PRODUCING` 상태 주문의 `quantity` 합)을 계산해, 다음 판정 기준에 따라 여유/부족/고갈 상태를 함께 표시한다.
  - 여유: `재고 ≥ 대기 수량`
  - 부족: `0 < 재고 < 대기 수량`
  - 고갈: `재고 == 0`

**제외 (다음 Phase 이후)**
- 실시간 대시보드(파일 변경 감지) — Phase 13

**변경/신규 파일**
- (수정) `View/ConsoleView.h` / `.cpp` — 모니터링 서브메뉴 문구 변경, 재고량 확인용 표시 함수·데이터 구조 추가
- (수정) `Controller/AppController.h` / `.cpp` — `HandleStockLevelMonitoring()` 추가, 모니터링 서브메뉴 분기에 `[2]` 연결
- (신규) `SampleOrderSystem-donggeon-0119.Tests/Phase12Tests.cpp` — 여유/부족/고갈 판정식 순수 로직 테스트
- `Model`/`Repository`는 변경 없음 (기존 `SampleRepository::GetAll()`, `OrderRepository::GetAll()`로 충분)

## 2. 결정 사항 (Phase 6~11과 동일한 원칙, 별도 검토 없이 채택)

1. **대기 수량 집계 위치**: `OrderRepository`에 전용 집계 메서드를 추가하지 않고 `AppController`에서 `orderRepository.GetAll()`을 순회하며 `sampleId`와 상태(`RESERVED`/`CONFIRMED`/`PRODUCING`)로 직접 필터링한다. 이 집계는 재고량 확인 화면 하나에서만 쓰이는 일회성 로직이라, `OrderRepository`에 "시료ID+상태 조합" 같은 특수 조회 메서드를 얹으면 범용성 없는 인터페이스만 늘어난다고 판단했다 (과설계 방지).
2. **판정 순서(경계값 처리)**: `재고 == 0`이고 대기 수량도 `0`인 경우(수요가 없는 신규 시료 등)를 "고갈"이 아니라 "여유"로 분류하기 위해, 반드시 **여유 → 부족 → 고갈** 순서로 검사한다 (`재고 ≥ 대기수량` 조건이 이 경계값을 자연스럽게 흡수함). 셋 중 배타적으로 하나만 매치하도록 if/else-if/else로 구현하고 별도 예외 케이스 코드를 추가하지 않는다.
3. **표시용 데이터 구조**: 계산 결과(시료ID/이름/재고/대기수량/판정)를 담는 작은 값 구조체 `StockLevelInfo`를 `View/ConsoleView.h`에 정의한다. 영속화되거나 다른 계층에서 재사용되는 도메인 모델이 아니라 순수 표시(view-model) 목적이므로 `Model/`이 아닌 `View/`에 둔다.
4. **`ProcessProductionQueue()` 선행 호출**: Phase 9~11과 동일하게, 방금 끝난 생산으로 재고/상태가 바뀐 최신값을 보여주기 위해 진입 시 먼저 호출한다.
5. **표시 순서**: 시료는 `SampleRepository::GetAll()`이 반환하는 순서(등록 순, `S-001`부터)를 그대로 따른다 — 별도 정렬 기준을 도입하지 않는다.

## 3. 설계 상세

### 3.1 `View/ConsoleView` 변경

```cpp
// ConsoleView.h

struct StockLevelInfo
{
    std::string sampleId;
    std::string sampleName;
    int stock;
    int pendingQuantity;
    std::string statusLabel; // "여유" | "부족" | "고갈"
};

class ConsoleView
{
public:
    ...
    // 모니터링 서브 메뉴 문구 변경: [1] 주문량 확인  [2] 재고량 확인  [0] 뒤로

    // 재고량 확인 (신규)
    void ShowStockLevelReport(const std::vector<StockLevelInfo>& rows);

private:
    ...
    void PrintStockLevelTableHeader();
    void PrintStockLevelRow(const StockLevelInfo& row);
};
```

```cpp
// ConsoleView.cpp
void ConsoleView::ShowMonitoringMenu()
{
    std::cout << "\n[모니터링]\n";
    std::cout << "[1] 주문량 확인  [2] 재고량 확인  [0] 뒤로\n";
    std::cout << "선택 > ";
}

void ConsoleView::ShowStockLevelReport(const std::vector<StockLevelInfo>& rows)
{
    std::cout << "\n재고량 확인 (총 " << rows.size() << "종)\n";
    if (rows.empty())
    {
        std::cout << "등록된 시료가 없습니다.\n";
        return;
    }
    PrintStockLevelTableHeader();
    for (const auto& row : rows)
    {
        PrintStockLevelRow(row);
    }
}

void ConsoleView::PrintStockLevelTableHeader()
{
    std::cout << std::left
        << std::setw(8) << "ID"
        << std::setw(22) << "이름"
        << std::setw(8) << "재고"
        << std::setw(10) << "대기수량"
        << std::setw(8) << "상태" << "\n";
}

void ConsoleView::PrintStockLevelRow(const StockLevelInfo& row)
{
    std::cout << std::left
        << std::setw(8) << row.sampleId
        << std::setw(22) << row.sampleName
        << std::setw(8) << row.stock
        << std::setw(10) << row.pendingQuantity
        << std::setw(8) << row.statusLabel << "\n";
}
```

### 3.2 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleStockLevelMonitoring();
```

```cpp
// AppController.cpp

void AppController::HandleMonitoringMenu()
{
    while (true)
    {
        view.ShowMonitoringMenu();
        int choice = view.ReadMonitoringMenuChoice();

        if (choice == 1)      { HandleOrderVolumeMonitoring(); }
        else if (choice == 2) { HandleStockLevelMonitoring(); }
        else if (choice == 0) { return; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleStockLevelMonitoring()
{
    ProcessProductionQueue();

    std::vector<StockLevelInfo> rows;
    for (const auto& sample : sampleRepository.GetAll())
    {
        int pending = 0;
        for (const auto& order : orderRepository.GetAll())
        {
            if (order.GetSampleId() != sample.GetId())
            {
                continue;
            }
            OrderStatus status = order.GetStatus();
            if (status == OrderStatus::RESERVED || status == OrderStatus::CONFIRMED ||
                status == OrderStatus::PRODUCING)
            {
                pending += order.GetQuantity();
            }
        }

        std::string statusLabel;
        if (sample.GetStock() >= pending)      statusLabel = "여유";
        else if (sample.GetStock() > 0)        statusLabel = "부족";
        else                                    statusLabel = "고갈";

        rows.push_back({sample.GetId(), sample.GetName(), sample.GetStock(), pending, statusLabel});
    }

    view.ShowStockLevelReport(rows);
}
```

## 4. 예상 콘솔 화면

```
[모니터링]
[1] 주문량 확인  [2] 재고량 확인  [0] 뒤로
선택 > 2

재고량 확인 (총 2종)
ID      이름                  재고    대기수량   상태
S-001   aa                    90      10         여유
S-002   TestFast              0       5          고갈
```

## 5. 수동 테스트 체크리스트 (검증 시간 단축 — 핵심만 확인)

- [ ] 빌드 성공
- [ ] 재고 ≥ 대기 수량인 시료 → "여유" 표기
- [ ] 0 < 재고 < 대기 수량인 시료 → "부족" 표기
- [ ] 재고 0 & 대기 수량 > 0인 시료 → "고갈" 표기

## 6. 단위 테스트 항목 (`Phase12Tests.cpp`)

- `StockLevelTest.Sufficient_StockGreaterOrEqualToPending_ReturnsSufficient` — 재고 100, 대기 50 → "여유"
- `StockLevelTest.Shortage_StockLessThanPendingButPositive_ReturnsShortage` — 재고 5, 대기 10 → "부족"
- `StockLevelTest.Depleted_StockZeroWithPositivePending_ReturnsDepleted` — 재고 0, 대기 10 → "고갈"
- `StockLevelTest.NoDemand_StockZeroAndPendingZero_ReturnsSufficientNotDepleted` — 재고 0, 대기 0 → "여유" (경계값이 "고갈"로 잘못 분류되지 않는지 확인)
- (제외) `AppController::HandleStockLevelMonitoring()`/`ConsoleView` 출력 — 콘솔 I/O라 수동 테스트로만 확인

## 7. 다음 Phase와의 인터페이스

- Phase 13(실시간 대시보드)은 이번 모니터링 집계 로직(주문량/재고량)을 그대로 재사용하면서, 파일 변경 감지 후 자동 재조회하는 화면으로 확장될 예정이다.
