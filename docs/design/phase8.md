# Phase 8 설계 — 주문 거절

[[../PLAN.md]] Phase 8 범위에 대한 상세 설계. [[phase7.md]]까지 구현한 코드(주문 승인 — 재고 충분/부족 케이스, 생산 큐 조회) 위에 얹는다. 아래 "결정이 필요한 사항"은 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- "주문" 메뉴에 `[4] 주문 거절` 항목 신설: `RESERVED` 주문 중 하나를 지정해 즉시 `REJECTED`로 전환한다.
- 거절은 재고/생산 큐에 아무 영향을 주지 않는다 (재고 차감 없음, 생산 큐 등록 없음) — 단순 상태 전환 + 저장.

**제외 (다음 Phase 이후)**
- 생산 라인 처리(FIFO, real-time) — Phase 9
- 출고 처리, 모니터링 — Phase 10 이후
- `REJECTED` 주문이 모니터링 집계에서 제외되는지에 대한 확인은 Phase 11에서 다시 다룬다 (PLAN.md Phase 8 항목 참고). 이번 Phase는 상태 전환만 책임진다.

**변경/신규 파일**
- (수정) `Model/OrderRepository.h` / `.cpp` — 변경 없음 (기존 `FindById`, `Save()`로 충분)
- (수정) `View/ConsoleView.h` / `.cpp` — 주문 메뉴에 `[4] 주문 거절` 추가, 거절 대상 ID 입력/결과 출력 함수 추가
- (수정) `Controller/AppController.h` / `.cpp` — `HandleRejectOrder()` 추가
- (신규) `SampleOrderSystem-donggeon-0119.Tests/OrderStatusTests.cpp` — 상태 전이 관련 순수 로직 테스트 ([[testing-setup.md]] 정책에 따라 Phase 7부터 병행하기로 했던 단위 테스트를 이번 Phase에서 처음 추가한다. Phase 7 구현 시점에는 반영되지 않았던 부분을 이번에 보완한다.)
- `.vcxproj`/`.vcxproj.filters`는 테스트 프로젝트에 신규 `.cpp` 1개 등록 필요 (메인 앱 `.vcxproj`는 변경 없음)

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **거절 대상 지정 방식**
   → **채택안**: Phase 6(승인)과 완전히 동일한 패턴을 따른다. `HandleListReservedOrders()`로 `RESERVED` 목록을 먼저 보여준 뒤, `PromptOrderIdToReject()`로 주문ID를 타이핑 입력받는다 (번호 선택이 아니라 ID 직접 입력).

2. **이미 처리된 주문(= `RESERVED`가 아닌 주문) 또는 존재하지 않는 주문ID로 거절 시도 시**
   → **채택안**: `HandleApproveOrder()`와 동일하게 "이미 처리되었거나 존재하지 않는 주문입니다." 오류로 통합 처리한다. 메시지 문구까지 그대로 재사용해 사용자 입장에서 승인/거절 두 흐름의 오류 처리가 일관되게 느껴지도록 한다.
   (대안) "거절"에 특화된 별도 문구(예: "거절할 수 없는 주문입니다.") — 굳이 구분할 실익이 없고 기존 문구가 이미 원인을 정확히 설명하고 있어 채택하지 않음.

3. **거절 처리 자체의 검증 규칙**
   → **채택안**: 재고/수량 관련 검증은 전혀 하지 않는다. `RESERVED` 상태이기만 하면 무조건 거절 가능하다 (PRD/PLAN 어디에도 거절에 대한 별도 조건이 없음).

4. **`Model/Order`, `Model/OrderRepository`에 신규 메서드가 필요한가**
   → **채택안**: 필요 없다. 승인 로직(Phase 6)에서 이미 `Order* FindById()`, `Order::SetStatus()`, `OrderRepository::Save()`가 모두 준비되어 있으므로 `Controller`에서 동일한 방식으로 조합하면 된다.

5. **단위 테스트 추가 범위**
   [[testing-setup.md]]에 따르면 Phase 7부터 각 Phase 설계 문서에 "단위 테스트 항목" 절을 추가하기로 했으나 Phase 7 구현 시점에는 실제로 반영되지 않았다 (콘솔 수동 테스트만 진행됨).
   → **채택안**: 이번 Phase에서 처음으로 테스트 프로젝트에 `.cpp`를 추가해 정책을 실행에 옮긴다. 다만 `AppController`의 거절 흐름 자체(콘솔 I/O + 두 리포지토리 조합)는 테스트 대상에서 제외한다 ([[testing-setup.md]] 2-2 "View/Controller의 콘솔 입출력은 테스트 대상에서 제외" 원칙). 대신 순수 `Model` 계층에서 검증 가능한 것만 테스트한다: `OrderStatusFromString`/`ToString`의 `REJECTED` 왕복 변환, `Order::SetStatus(REJECTED)` 이후 `GetStatus()`가 정확히 반영되는지.
   (대안) `AppController`까지 포함한 통합 테스트를 작성 — 파일 I/O(`OrderRepository`가 생성자에서 바로 `Load()`)까지 얽혀 있어 임시 파일 경로를 매번 준비해야 하는 등 이번 Phase 범위에서는 과함. 필요해지면 Phase 15(단위 테스트 정리)에서 재논의한다.
   (기존 격차 처리) Phase 7의 "부족분 계산", "생산 큐 정렬" 관련 테스트가 아직 없다는 점은 이번 Phase 범위 밖이며, 손대지 않는다.

> 위 5가지는 특별한 의견이 없으면 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 `View/ConsoleView` 변경

```cpp
// ConsoleView.h

// 주문 서브 메뉴 문구 변경: [1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [4] 주문 거절  [0] 뒤로

// 주문 거절 (신규)
std::string PromptOrderIdToReject();
void ShowOrderRejected(const Order& order);
```

```cpp
// ConsoleView.cpp

void ConsoleView::ShowOrderMenu()
{
    std::cout << "\n[주문]\n";
    std::cout << "[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [4] 주문 거절  [0] 뒤로\n";
    std::cout << "선택 > ";
}

std::string ConsoleView::PromptOrderIdToReject()
{
    std::cout << "거절할 주문ID > ";
    std::string orderId;
    std::getline(std::cin, orderId);
    return orderId;
}

void ConsoleView::ShowOrderRejected(const Order& order)
{
    std::cout << "\n주문 거절 완료. 주문ID: " << order.GetOrderId()
        << ", 상태: " << ToString(order.GetStatus()) << "\n";
}
```

### 3.2 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleRejectOrder();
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
        else if (choice == 4) { HandleRejectOrder(); }
        else if (choice == 0) { return; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleRejectOrder()
{
    HandleListReservedOrders();

    std::string orderId = view.PromptOrderIdToReject();
    Order* order = orderRepository.FindById(orderId);
    if (!order || order->GetStatus() != OrderStatus::RESERVED)
    {
        view.ShowError("이미 처리되었거나 존재하지 않는 주문입니다.");
        return;
    }

    order->SetStatus(OrderStatus::REJECTED);
    orderRepository.Save();

    view.ShowOrderRejected(*order);
}
```

### 3.3 신규 테스트 파일

```cpp
// SampleOrderSystem-donggeon-0119.Tests/OrderStatusTests.cpp
#include <gtest/gtest.h>
#include "Model/OrderStatus.h"
#include "Model/Order.h"

TEST(OrderStatusTest, ToString_Rejected_ReturnsRejectedText)
{
    EXPECT_STREQ(ToString(OrderStatus::REJECTED), "REJECTED");
}

TEST(OrderStatusTest, FromString_Rejected_RoundTrips)
{
    EXPECT_EQ(OrderStatusFromString("REJECTED"), OrderStatus::REJECTED);
}

TEST(OrderTest, SetStatus_Rejected_UpdatesStatus)
{
    Order order("O-001", "S-001", "고객A", 10);
    ASSERT_EQ(order.GetStatus(), OrderStatus::RESERVED);

    order.SetStatus(OrderStatus::REJECTED);

    EXPECT_EQ(order.GetStatus(), OrderStatus::REJECTED);
}
```

`SampleOrderSystem-donggeon-0119.Tests.vcxproj`/`.vcxproj.filters`에 `OrderStatusTests.cpp`를 `ClCompile`로 등록해야 한다. `Model/Order.cpp`, `Model/OrderStatus.cpp`는 이미 [[testing-setup.md]] 3.3절 방식대로 테스트 프로젝트에 상대 경로로 포함되어 있어야 하므로(Phase 7 인프라 구축 시 반영됨), 별도 추가 없이 그대로 링크된다.

## 4. 예상 콘솔 화면 (예시)

```
[주문]
[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [4] 주문 거절  [0] 뒤로
선택 > 4

접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-004    S-001    팹리스 D사   5      RESERVED    2026-07-15 13:00:00

거절할 주문ID > O-004

주문 거절 완료. 주문ID: O-004, 상태: REJECTED

(이미 처리된 주문을 다시 거절 시도할 경우)
거절할 주문ID > O-004
[오류] 이미 처리되었거나 존재하지 않는 주문입니다.
```

## 5. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 8 항목 확장)

- [ ] 빌드 성공 (메인 앱 + 테스트 프로젝트 둘 다)
- [ ] `RESERVED` 상태 주문 하나를 거절 처리 → "주문 거절 완료" 메시지와 함께 상태가 `REJECTED`로 표시된다
- [ ] "접수된 주문 목록"(RESERVED만 표시)에서 방금 거절한 주문이 더 이상 보이지 않는다
- [ ] 거절 처리 대상 시료의 재고가 전혀 변하지 않았는지 "시료 목록"에서 확인한다 (거절은 재고에 영향 없음)
- [ ] 이미 거절된 주문의 주문ID로 다시 거절 시도 → "이미 처리되었거나 존재하지 않는 주문입니다." 오류가 뜬다
- [ ] 이미 승인(`CONFIRMED`)되거나 생산 큐(`PRODUCING`)에 등록된 주문ID로 거절 시도 → 동일한 오류가 뜬다 (RESERVED가 아니면 모두 거절 불가)
- [ ] 존재하지 않는 주문ID로 거절 시도 → 동일한 오류 메시지가 뜬다
- [ ] 프로그램을 재시작해도 거절 상태(`REJECTED`)가 그대로 유지되는지 확인 (영속성 회귀)
- [ ] Phase 1~7의 시료/주문 등록·조회·검색·영속성·승인·생산 큐 조회 기능이 이번 변경으로 깨지지 않았는지 간단히 재확인 (회귀 확인)

## 6. 단위 테스트 항목 ([[testing-setup.md]] 정책 반영)

- `OrderStatusTest.ToString_Rejected_ReturnsRejectedText` — `ToString(OrderStatus::REJECTED)`가 `"REJECTED"`를 반환하는지
- `OrderStatusTest.FromString_Rejected_RoundTrips` — `OrderStatusFromString("REJECTED")`가 `OrderStatus::REJECTED`를 반환하는지 (JSON 영속성 round-trip의 전제 조건)
- `OrderTest.SetStatus_Rejected_UpdatesStatus` — 신규 접수 생성자로 만든 `RESERVED` 주문에 `SetStatus(REJECTED)` 호출 시 `GetStatus()`가 정확히 갱신되는지
- (제외) `AppController::HandleRejectOrder()` 자체, `OrderRepository` 파일 저장/재로드 왕복 — 콘솔 I/O 및 파일 I/O가 섞여 있어 이번 Phase에서는 수동 테스트로만 확인 (5절 참고)

## 7. 다음 Phase와의 인터페이스 고려사항

- `HandleRejectOrder()`는 `HandleApproveOrder()`와 동일한 구조(목록 표시 → ID 입력 → 상태 검증 → 전환 → 저장)를 따르므로, Phase 9(생산 라인 처리)에서 `PRODUCING → CONFIRMED` 자동 전환 로직을 만들 때도 동일한 "조회 → 검증 → 전환 → 저장" 패턴을 재사용할 수 있다.
- 이번 Phase에서 처음 추가되는 테스트 프로젝트 `.cpp` 파일 등록 절차(`.vcxproj`/`.vcxproj.filters`에 `ClCompile` 추가)는 Phase 9 이후 계속 늘어날 단위 테스트 파일에도 동일하게 적용된다.
- `REJECTED` 주문은 Phase 11(모니터링 — 주문량 확인)에서 집계 제외 대상으로 다시 다뤄지며, 이번 Phase는 상태 값만 정확히 세팅해두면 된다.
