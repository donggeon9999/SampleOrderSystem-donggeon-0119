# Phase 10 설계 — 출고 처리

[[../PLAN.md]] Phase 10 범위에 대한 상세 설계. [[phase9.md]]까지 구현한 코드(생산 라인 real-time 처리) 위에 얹는다.

## 1. 범위 확인

**포함**
- 메인 메뉴에 `[4] 출고 처리` 항목 신설: `CONFIRMED` 상태 주문 목록을 먼저 보여준 뒤, 주문ID를 입력받아 `RELEASE`로 전환한다.
- 출고는 재고에 영향을 주지 않는다 (단순 상태 전환 + 저장).

**제외 (다음 Phase 이후)**
- 모니터링 — Phase 11~13

**변경/신규 파일**
- (수정) `View/ConsoleView.h` / `.cpp` — 출고 대상 ID 입력/결과 출력 함수 추가
- (수정) `Controller/AppController.h` / `.cpp` — `HandleReleaseOrder()` 추가, 메인 메뉴 분기에 `[4]` 연결
- (신규) `SampleOrderSystem-donggeon-0119.Tests/Phase10Tests.cpp` — 상태 전이 순수 로직 테스트
- `Model`/`OrderRepository`는 변경 없음 (기존 `FindByStatus`, `FindById`, `SetStatus`, `Save`로 충분)

## 2. 결정 사항 (Phase 6~9와 동일한 패턴을 그대로 따름 — 별도 검토 없이 채택)

1. **메뉴 구조**: "주문" 서브메뉴에 넣지 않고 메인 메뉴에 `[4] 출고 처리`를 바로 둔다. 승인/거절과 달리 별도 하위 기능이 늘어날 여지가 적고(PLAN에도 출고 처리는 단일 동작), 생산 라인(`[3]`)과 동일하게 최상위에 두는 편이 사용자 동선상 자연스럽다.
2. **대상 지정 방식**: 승인/거절과 동일 — `CONFIRMED` 목록을 먼저 보여준 뒤 주문ID를 타이핑으로 입력받는다.
3. **오류 메시지**: `CONFIRMED`가 아니거나 존재하지 않는 주문ID는 승인/거절과 동일한 문구 "이미 처리되었거나 존재하지 않는 주문입니다."로 통합한다.
4. **`ProcessProductionQueue()` 선행 호출**: 방금 생산이 완료되어 `CONFIRMED`로 갓 전환된 주문도 출고 목록에 즉시 나타나도록, `HandleReleaseOrder()` 진입 시에도 Phase 9의 `ProcessProductionQueue()`를 먼저 호출한다 (`HandleApproveOrder`/`HandleProductionQueue`와 동일한 관례).
5. **재고 검증 없음**: 출고는 재고를 다루지 않으므로 `Sample` 조회/검증이 필요 없다.

## 3. 설계 상세

### 3.1 `View/ConsoleView` 변경

```cpp
// ConsoleView.h

// 메인 메뉴 문구 변경: [1] 시료 관리 [2] 주문 [3] 생산 라인 [4] 출고 처리 [0] 종료

// 출고 처리 (신규)
std::string PromptOrderIdToRelease();
void ShowOrderReleased(const Order& order);
```

```cpp
// ConsoleView.cpp
std::string ConsoleView::PromptOrderIdToRelease()
{
    std::cout << "출고할 주문ID > ";
    std::string orderId;
    std::getline(std::cin, orderId);
    return orderId;
}

void ConsoleView::ShowOrderReleased(const Order& order)
{
    std::cout << "\n출고 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus()) << "\n";
}
```

### 3.2 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleReleaseOrder();
```

```cpp
// AppController.cpp

void AppController::Run()
{
    ProcessProductionQueue();
    while (true)
    {
        view.ShowMainMenu();
        int choice = view.ReadMenuChoice();

        if (choice == 1)      { HandleSampleMenu(); }
        else if (choice == 2) { HandleOrderMenu(); }
        else if (choice == 3) { HandleProductionQueue(); }
        else if (choice == 4) { HandleReleaseOrder(); }
        else if (choice == 0) { break; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleReleaseOrder()
{
    ProcessProductionQueue();

    auto confirmed = orderRepository.FindByStatus(OrderStatus::CONFIRMED);
    view.ShowOrderList(confirmed);

    std::string orderId = view.PromptOrderIdToRelease();
    Order* order = orderRepository.FindById(orderId);
    if (!order || order->GetStatus() != OrderStatus::CONFIRMED)
    {
        view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.");
        return;
    }

    order->SetStatus(OrderStatus::RELEASE);
    orderRepository.Save();

    view.ShowOrderReleased(*order);
}
```

`ShowOrderList`는 Phase 4에서 만든 표 포맷을 그대로 재사용한다 (제목이 "접수된 주문 목록"으로 고정되어 있어 `CONFIRMED` 목록에 그대로 써도 의미상 어색하지 않은 수준 — 필요하면 추후 제목만 파라미터화할 수 있으나 이번 Phase에서는 최소 변경 원칙에 따라 그대로 둔다).

## 4. 예상 콘솔 화면

```
[1] 시료 관리
[2] 주문
[3] 생산 라인
[4] 출고 처리
[0] 종료
선택 > 4

접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-001    S-001    ag           100    CONFIRMED   2026-07-15 16:22:49

출고할 주문ID > O-001

출고 완료. 주문ID: O-001, 상태: RELEASE
```

## 5. 수동 테스트 체크리스트 (검증 시간 단축 — 핵심 3가지만 확인)

- [ ] 빌드 성공
- [ ] `CONFIRMED` 주문 출고 → `RELEASE`로 전환되고 이후 출고 대상 목록에서 사라진다
- [ ] `CONFIRMED`가 아닌 주문ID로 출고 시도 → "이미 처리되었거나 존재하지 않는 주문입니다." 오류

## 6. 단위 테스트 항목 (`Phase10Tests.cpp`)

- `OrderStatusTest.ToString_Release_ReturnsReleaseText` — `ToString(OrderStatus::RELEASE)` == `"RELEASE"`
- `OrderStatusTest.FromString_Release_RoundTrips`
- `OrderTest.SetStatus_Release_UpdatesStatus` — `CONFIRMED` → `RELEASE` 전이 확인
- (제외) `AppController::HandleReleaseOrder()` 자체 — 콘솔 I/O라 수동 테스트로만 확인 (기존 원칙 유지)

## 7. 다음 Phase와의 인터페이스

- Phase 11(모니터링 — 주문량 확인)에서 `RELEASE` 상태 건수도 집계 대상에 포함된다 (`REJECTED`만 제외).
