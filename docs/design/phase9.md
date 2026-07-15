# Phase 9 설계 — 생산 라인 처리 (FIFO, real-time 기준)

[[../PLAN.md]] Phase 9 범위에 대한 상세 설계. [[phase8.md]]까지 구현한 코드(주문 승인/거절, 생산 큐 조회) 위에 얹는다. 이번 Phase는 지금까지 중 가장 로직이 무거우므로, 아래 "결정이 필요한 사항"을 반드시 리뷰 후 확정한다.

## 1. 범위 확인

**포함**
- 생산 큐(Phase 7의 `GetProductionQueue()`, FIFO)의 **head 항목**에 대해서만 실제 생산을 진행한다. head 하나만 "생산 중"이고 나머지는 대기.
- 실 생산량 = `ceil(부족분 / 수율)` (부족분 = 주문 수량 − **승인 시점** 재고). 이 값은 **승인 시점(Phase 6/7의 `HandleApproveOrder`가 `PRODUCING` 전환하는 순간)에 확정**되어 `Order`에 저장된다.
- 총 생산 시간(분) = `평균 생산시간 * 실 생산량`. **real-time(벽시계) 기준**으로 흐른다 — 프로그램 내부 타이머로 대기하지 않고, "head가 된 시각"을 저장해 두었다가 이후 아무 시점에 `현재 시각 - 생산 시작 시각 ≥ 총 생산 시간`인지 검사한다.
- **프로그램 실행/종료와 무관하게 처리**: 생산 시작 시각을 `orders.json`에 영속화하고, 프로그램이 꺼져 있던 동안 흐른 시간도 그대로 인정한다. 재실행 시 이미 끝났어야 할 항목은 즉시 정리(재고 반영 + `CONFIRMED` 전환)한다. 여러 건이 연쇄적으로 이미 끝났어도 순서대로 모두 정리한다.
- 완료된 head를 큐에서 제거(=상태를 `CONFIRMED`로 바꿔 `GetProductionQueue()` 결과에서 자연히 빠지게 함)하면 다음 항목이 새 head가 되고, **그 시점의 실제 시각**을 새 생산 시작 시각으로 기록한다.
- "생산 라인" 메뉴에서 **현재 처리 중 항목**(생산 시작 시각/경과 시간/필요 시간)과 **대기 큐**를 함께 표시한다.

**제외 (다음 Phase 이후)**
- 출고 처리 — Phase 10
- 모니터링 — Phase 11~13

**변경/신규 파일**
- (수정) `Model/Order.h` / `.cpp` — `requiredProductionQuantity`, `productionStartedAt` 필드 추가
- (수정) `Util/OrderJsonUtil.h` / `.cpp` — 신규 필드 직렬화/역직렬화 (구버전 파일과의 하위 호환 처리 포함)
- (신규) `Util/TimeUtil.h` / `.cpp` — `NowTimestamp()`, `MinutesBetween(from, to)` — `Order.cpp`에 있던 타임스탬프 로직을 재사용 가능한 유틸로 승격
- (수정) `Model/Order.cpp` — 자체 `CurrentTimestamp()` 대신 `Util/TimeUtil::NowTimestamp()` 사용
- (수정) `Controller/AppController.h` / `.cpp` — `HandleApproveOrder()`에 실 생산량 계산·저장 추가, `ProcessProductionQueue()`(신규, 큐 진행/완료 판정) 추가, `HandleProductionQueue()` 확장(현재 처리 중 + 대기 큐 표시)
- (수정) `View/ConsoleView.h` / `.cpp` — `ShowProductionStatus(...)` 신규 (현재 처리 중 항목 상세 + 대기 큐)
- (신규) `SampleOrderSystem-donggeon-0119.Tests/Phase9Tests.cpp` — 실 생산량/총 생산 시간 계산, 완료 판정 순수 로직 테스트 ([[testing-setup.md]] 정책, Phase 8에서 시작한 `PhaseN Tests.cpp` 네이밍 컨벤션을 따름)
- `.vcxproj`/`.vcxproj.filters` — 메인 앱에 `Util/TimeUtil.*` 추가, 테스트 프로젝트에 `Phase9Tests.cpp` 및 `Util/TimeUtil.cpp` 추가

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **실 생산량을 승인 시점에 계산해 `Order`에 저장한다**
   Phase 7 설계(`docs/design/phase7.md` 6절)에서 이미 "Phase 9에서 `Order` 스키마 변경이 필요하다"고 예고했던 부분이다. `AppController::HandleApproveOrder()`에서 `RemoveStock()`이 실패해 `PRODUCING`으로 전환하는 바로 그 지점에서, `부족분 = quantity - stock`(이때 `stock`은 아직 차감되지 않은 값)을 구하고 `requiredProductionQuantity = ceil(부족분 / yieldRate)`를 계산해 `order->SetRequiredProductionQuantity(...)`로 저장한다.
   → **채택안**: 이 값은 "얼마나 부족했는지"가 아니라 "실제로 얼마를 만들어야 하는지(정수, 재고에 그대로 더해질 값)"를 직접 저장한다. 이후 생산 시간 계산·완료 시 재고 반영 모두 이 저장된 값만 사용하고, 완료 시점에 다시 수율을 곱하거나 나누지 않는다 (PLAN.md 주의사항의 "생산한 만큼 그대로 재고에 더함" 규칙을 코드로 강제하기 위함).
   (대안) "부족분"만 저장하고 필요할 때마다 `ceil(부족분/수율)`을 재계산 — 시료의 수율이 바뀌지 않는 한 결과는 같지만, "재고 반영 시 재계산해서 수율을 다시 적용하는 실수"가 나올 여지를 원천 차단하기 위해 최종 값(실 생산량)을 직접 저장하는 편을 채택한다.

2. **생산 시작 시각(`productionStartedAt`)은 언제, 어떻게 기록하는가**
   → **채택안**: `Order`에 문자열 필드로 추가하고 기본값은 빈 문자열(`""`, "아직 head가 된 적 없음")이다. 큐를 조회/처리하는 시점(`ProcessProductionQueue()`)에 현재 head의 이 값이 비어 있으면 "지금 막 head가 되었다"고 보고 `NowTimestamp()`로 채워 즉시 저장한다. 이후 이 값은 해당 주문이 완료되어 `CONFIRMED`로 바뀔 때까지 고정된다.

3. **큐 진행/완료 판정 로직을 어디서, 언제 실행하는가**
   PLAN.md 설명대로 "타이머를 돌리며 대기"하지 않고 "아무 시점에 접근했을 때 검사"하는 방식이므로, 어떤 진입점에서 이 검사를 트리거할지가 핵심 결정이다.
   → **채택안**: `AppController`에 `private void ProcessProductionQueue()`를 추가하고, 다음 세 지점에서 호출한다.
   - **`Run()` 시작 시(메인 루프 진입 전 1회)**: 프로그램을 껐다 켰을 때 그 사이 흐른 시간을 즉시 반영 (PLAN의 "재시작 견고성" 요구사항).
   - **`HandleProductionQueue()` 진입 시**: 사용자가 메인 메뉴에서 대기하다가 한참 뒤에 `[3] 생산 라인`을 선택해도, 화면에 표시되는 순간의 최신 상태를 보장한다.
   - **`HandleApproveOrder()` 진입 시(목록 조회 전)**: 생산 큐 완료로 재고가 방금 늘었을 수 있으므로, 새 주문을 승인하기 직전에 최신 재고를 기준으로 충분/부족을 판단하게 한다.
   (대안) 메인 루프의 매 반복마다(`ShowMainMenu()` 직전) 호출 — 이러면 `HandleOrderMenu()`처럼 자체 `while(true)` 서브 루프를 도는 화면에서는 그 서브 루프에 머무는 동안 갱신되지 않는 문제가 남아 위 3개 지점 방식과 결국 동일한 보완이 필요하다. 서브 루프 진입점마다 명시적으로 호출하는 편이 "언제 최신 상태가 보장되는지"가 코드상 명확해 채택하지 않음.
   `ProcessProductionQueue()` 자체는 실행 시점에 완료 가능한 항목을 **연쇄적으로 모두** 정리한다 (한 번 호출로 큐에 3건이 밀려 있고 모두 완료 조건을 만족했다면 3건 다 `CONFIRMED`로 정리).

4. **구버전 `orders.json`(Phase 7/8에서 이미 생성된, 신규 필드가 없는 `PRODUCING` 주문)을 어떻게 다루는가**
   현재 저장소의 `data/orders.json`에는 이미 Phase 7/8 테스트 중 생성된 `PRODUCING` 주문(`requiredProductionQuantity`/`productionStartedAt` 없음)이 존재한다.
   → **채택안**: `OrderJsonUtil::Deserialize`가 두 필드를 **선택적**으로 파싱한다 — JSON에 키가 없으면 `requiredProductionQuantity = -1`(미계산 상태를 뜻하는 sentinel), `productionStartedAt = ""`로 기본값을 채워 로드한다. `ProcessProductionQueue()`는 head의 `requiredProductionQuantity < 0`을 발견하면, "지금 시점"을 승인 시점으로 간주해 `주문수량 - 현재 시료 재고`로 부족분을 근사 계산하고 `ceil(.../수율)`을 구해 그 자리에서 확정·저장한다 (경고 로그 없이 자연스럽게 채움 — 이 프로젝트는 아직 개발 단계이고 실 운영 데이터가 아니므로 별도 마이그레이션 도구 없이 최초 접근 시점에 보정하는 것으로 충분하다고 판단).
   (대안) 별도 마이그레이션 스크립트나 수동 데이터 수정 요청 — 이번 프로젝트 규모에서는 과함.

5. **`Util/TimeUtil` 신설 여부**
   현재 `Order.cpp`의 익명 네임스페이스에 `CurrentTimestamp()`가 있지만 외부에서 재사용할 수 없고, "두 시각 문자열 사이의 분(minute) 차이" 계산 로직도 아직 없다.
   → **채택안**: `Util/TimeUtil.h/.cpp`를 신규 추가해 `std::string NowTimestamp()`(기존 `Order::CurrentTimestamp()`를 이곳으로 이동)와 `double MinutesBetween(const std::string& from, const std::string& to)`(둘 다 `"YYYY-MM-DD HH:MM:SS"` 포맷, `std::get_time`으로 파싱 후 `std::mktime` 차이를 60으로 나눔)를 제공한다. `Order.cpp`는 이제 `TimeUtil::NowTimestamp()`를 호출하도록 수정한다. 순수 로직(문자열 두 개 → 분 차이)이라 단위 테스트하기도 쉬워진다는 부수 이점이 있다.

6. **재고 반영 시점과 완료 이후 표시**
   → **채택안**: 완료 판정 시 `Sample::AddStock(requiredProductionQuantity)` → `sampleRepository.Save()` → `order->SetStatus(CONFIRMED)` → `orderRepository.Save()` 순서로 처리한다 (Phase 6의 "재고 먼저, 주문 상태 나중" 순서와 동일한 관례를 유지). `productionStartedAt`/`requiredProductionQuantity` 필드는 `CONFIRMED` 전환 후에도 지우지 않고 그대로 둔다 (감사(audit) 목적 — "이 주문이 얼마나 부족해서 얼마를 생산했는지" 기록이 남아 있으면 이후 모니터링/디버깅에 유용하고, 지울 이유도 없다).

7. **"생산 라인" 메뉴 화면 구성**
   → **채택안**: Phase 7에서 만든 `ShowProductionQueue(queue)`는 그대로 두되(내부적으로 더는 메인 화면에서 직접 쓰이지 않지만 테스트/재사용 가능성을 위해 유지), `HandleProductionQueue()`는 새 `ConsoleView::ShowProductionStatus(head, sample, elapsedMinutes, totalMinutes, waitingQueue)`를 호출하도록 확장한다. 큐가 비어 있으면 기존 `ShowProductionQueue(빈 벡터)`의 "대기 중인 생산 큐가 없습니다" 메시지를 그대로 재사용한다.

> 위 7가지는 특별한 의견이 없으면 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 `Util/TimeUtil` (신규)

```cpp
// Util/TimeUtil.h
#pragma once
#include <string>

namespace TimeUtil
{
    std::string NowTimestamp();   // "YYYY-MM-DD HH:MM:SS", 로컬 시각

    // from, to는 모두 NowTimestamp()와 같은 포맷. (to - from)을 분 단위로 반환.
    double MinutesBetween(const std::string& from, const std::string& to);
}
```

```cpp
// Util/TimeUtil.cpp
#include "TimeUtil.h"
#include <ctime>
#include <iomanip>
#include <sstream>

namespace TimeUtil
{
    namespace
    {
        std::time_t ParseTimestamp(const std::string& text)
        {
            std::tm tm{};
            std::istringstream iss(text);
            iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
            return std::mktime(&tm);
        }
    }

    std::string NowTimestamp()
    {
        std::time_t now = std::time(nullptr);
        std::tm localTime{};
        localtime_s(&localTime, &now);

        std::ostringstream oss;
        oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    double MinutesBetween(const std::string& from, const std::string& to)
    {
        std::time_t fromTime = ParseTimestamp(from);
        std::time_t toTime = ParseTimestamp(to);
        return std::difftime(toTime, fromTime) / 60.0;
    }
}
```

`Model/Order.cpp`의 `CurrentTimestamp()`는 제거하고 `TimeUtil::NowTimestamp()` 호출로 교체한다.

### 3.2 `Model/Order` 변경

```cpp
// Order.h
class Order
{
public:
    Order(std::string orderId, std::string sampleId, std::string customerName, int quantity);

    Order(std::string orderId, std::string sampleId, std::string customerName, int quantity,
          OrderStatus status, std::string orderedAt,
          int requiredProductionQuantity = -1, std::string productionStartedAt = "");

    const std::string& GetOrderId() const;
    const std::string& GetSampleId() const;
    const std::string& GetCustomerName() const;
    int GetQuantity() const;
    OrderStatus GetStatus() const;
    void SetStatus(OrderStatus status);
    const std::string& GetOrderedAt() const;

    // 신규: 생산 큐 처리용
    int GetRequiredProductionQuantity() const;         // -1 = 아직 계산 안 됨
    void SetRequiredProductionQuantity(int quantity);
    const std::string& GetProductionStartedAt() const; // "" = 아직 head였던 적 없음
    void SetProductionStartedAt(std::string timestamp);

private:
    std::string orderId;
    std::string sampleId;
    std::string customerName;
    int quantity;
    OrderStatus status;
    std::string orderedAt;
    int requiredProductionQuantity = -1;
    std::string productionStartedAt;
};
```

4-인자 생성자(신규 접수)는 `requiredProductionQuantity(-1)`, `productionStartedAt("")`로 초기화한다. 8-인자 생성자(로드 재구성)는 마지막 두 인자에 기본값을 두어 기존 6-인자 호출부(있다면)도 그대로 컴파일된다.

### 3.3 `Util/OrderJsonUtil` 변경

```cpp
// Serialize: 항상 두 필드를 기록 (고정 스키마 유지)
oss << "    \"requiredProductionQuantity\": " << order.GetRequiredProductionQuantity() << ",\n";
oss << "    \"orderedAt\": \"" << EscapeString(order.GetOrderedAt()) << "\",\n";
oss << "    \"productionStartedAt\": \"" << EscapeString(order.GetProductionStartedAt()) << "\"\n";
```

```cpp
// Deserialize: 두 필드는 선택적(optional)으로 처리 — 없으면 각각 -1, ""로 기본값
std::optional<double> requiredProductionQuantity;
std::optional<std::string> productionStartedAt;
// ... key 분기에 "requiredProductionQuantity"(숫자), "productionStartedAt"(문자열) 추가 ...

// 필수 필드 검증에는 이 두 개를 포함하지 않는다 (없어도 로드 성공해야 구버전 파일과 호환됨)
outOrder = Order(*orderId, *sampleId, *customerName, static_cast<int>(*quantity),
    OrderStatusFromString(*status), *orderedAt,
    requiredProductionQuantity ? static_cast<int>(*requiredProductionQuantity) : -1,
    productionStartedAt ? *productionStartedAt : "");
```

### 3.4 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void ProcessProductionQueue();
```

```cpp
// AppController.cpp

void AppController::Run()
{
    ProcessProductionQueue();   // 재시작 사이 흐른 시간을 즉시 반영

    while (true)
    {
        view.ShowMainMenu();
        int choice = view.ReadMenuChoice();
        // ... 기존과 동일 ...
    }
}

void AppController::HandleApproveOrder()
{
    ProcessProductionQueue();   // 완료된 생산이 방금 재고를 채웠을 수 있으므로 먼저 반영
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

    int shortage = order->GetQuantity() - sample->GetStock();
    if (shortage > 0)
    {
        int required = static_cast<int>(std::ceil(shortage / sample->GetYieldRate()));
        order->SetRequiredProductionQuantity(required);
        order->SetStatus(OrderStatus::PRODUCING);
        orderRepository.Save();
        view.ShowOrderProducing(*order, *sample);
        return;
    }

    sample->RemoveStock(order->GetQuantity());
    sampleRepository.Save();
    order->SetStatus(OrderStatus::CONFIRMED);
    orderRepository.Save();

    view.ShowOrderApproved(*order, *sample);
}

void AppController::ProcessProductionQueue()
{
    while (true)
    {
        auto queue = orderRepository.GetProductionQueue();
        if (queue.empty())
        {
            return;
        }

        Order* head = orderRepository.FindById(queue.front()->GetOrderId());
        Sample* sample = sampleRepository.FindById(head->GetSampleId());
        if (!sample)
        {
            return; // 방어적 처리 (이론상 도달하지 않음)
        }

        if (head->GetRequiredProductionQuantity() < 0)
        {
            int shortage = (std::max)(0, head->GetQuantity() - sample->GetStock());
            int required = shortage == 0 ? 0
                : static_cast<int>(std::ceil(shortage / sample->GetYieldRate()));
            head->SetRequiredProductionQuantity(required);
            orderRepository.Save();
        }

        if (head->GetProductionStartedAt().empty())
        {
            head->SetProductionStartedAt(TimeUtil::NowTimestamp());
            orderRepository.Save();
            return; // 방금 시작했으므로 이번 호출에서는 완료 판정하지 않는다
        }

        double totalMinutes = sample->GetAvgProductionTimeMin() * head->GetRequiredProductionQuantity();
        double elapsedMinutes = TimeUtil::MinutesBetween(head->GetProductionStartedAt(), TimeUtil::NowTimestamp());

        if (elapsedMinutes < totalMinutes)
        {
            return; // 아직 진행 중
        }

        sample->AddStock(head->GetRequiredProductionQuantity());
        sampleRepository.Save();
        head->SetStatus(OrderStatus::CONFIRMED);
        orderRepository.Save();
        // 다음 반복에서 새 head를 다시 조회 → 새 head는 productionStartedAt이 비어 있으므로
        // 이번 함수 호출 안에서 바로 "지금"을 시작 시각으로 기록하고 다음 완료 여부까지 이어서 검사한다.
    }
}

void AppController::HandleProductionQueue()
{
    ProcessProductionQueue();

    auto queue = orderRepository.GetProductionQueue();
    if (queue.empty())
    {
        view.ShowProductionQueue(queue);
        return;
    }

    const Order* head = queue.front();
    Sample* sample = sampleRepository.FindById(head->GetSampleId());
    double totalMinutes = sample->GetAvgProductionTimeMin() * head->GetRequiredProductionQuantity();
    double elapsedMinutes = TimeUtil::MinutesBetween(head->GetProductionStartedAt(), TimeUtil::NowTimestamp());

    std::vector<const Order*> waiting(queue.begin() + 1, queue.end());
    view.ShowProductionStatus(*head, *sample, elapsedMinutes, totalMinutes, waiting);
}
```

### 3.5 `View/ConsoleView` 변경

```cpp
// ConsoleView.h에 추가
void ShowProductionStatus(const Order& head, const Sample& sample,
    double elapsedMinutes, double totalMinutes, const std::vector<const Order*>& waitingQueue);
```

```cpp
// ConsoleView.cpp
void ConsoleView::ShowProductionStatus(const Order& head, const Sample& sample,
    double elapsedMinutes, double totalMinutes, const std::vector<const Order*>& waitingQueue)
{
    double remaining = (std::max)(0.0, totalMinutes - elapsedMinutes);
    std::cout << "\n[현재 처리 중] 주문ID: " << head.GetOrderId()
        << ", 시료ID: " << sample.GetId()
        << ", 실 생산량: " << head.GetRequiredProductionQuantity()
        << ", 생산 시작 시각: " << head.GetProductionStartedAt()
        << ", 경과 시간: " << elapsedMinutes << "분"
        << ", 필요 시간: " << totalMinutes << "분"
        << ", 남은 시간: " << remaining << "분\n";

    std::cout << "\n[대기 중] (총 " << waitingQueue.size() << "건)\n";
    if (waitingQueue.empty())
    {
        std::cout << "대기 중인 주문이 없습니다.\n";
        return;
    }
    PrintOrderTableHeader();
    for (const auto* order : waitingQueue)
    {
        PrintOrderRow(*order);
    }
}
```

## 4. 예상 콘솔 화면 (예시)

```
[주문]
[1] 주문 접수  [2] 접수된 주문 목록  [3] 주문 승인  [4] 주문 거절  [0] 뒤로
선택 > 3

접수된 주문 목록 (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-005    S-002    팹리스 E사   120    RESERVED    2026-07-15 14:00:00

승인할 주문ID > O-005

재고 부족으로 생산 큐에 등록되었습니다. 주문ID: O-005, 상태: PRODUCING, 현재 재고(S-002): 100, 부족 수량: 20

(메인 메뉴로 돌아가 생산 라인 조회)
[1] 시료 관리
[2] 주문
[3] 생산 라인
[0] 종료
선택 > 3

[현재 처리 중] 주문ID: O-005, 시료ID: S-002, 실 생산량: 40, 생산 시작 시각: 2026-07-15 14:00:03, 경과 시간: 0.05분, 필요 시간: 40분, 남은 시간: 39.95분

[대기 중] (총 0건)
대기 중인 주문이 없습니다.

(필요 시간이 지난 뒤 다시 진입)
선택 > 3

주문 승인 완료...  (X) -- 아니라 --
[현재 처리 중] ... (다음 대기 주문이 있다면 그 주문이 표시됨)

[대기 중] (총 0건)
대기 중인 주문이 없습니다.

("시료 목록"에서 확인 시 재고가 실 생산량만큼 늘고, "접수된 주문 목록"에는 더 이상 O-005가 보이지 않음 — CONFIRMED로 전환됨)
```

## 5. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 9 항목 확장)

- [ ] 빌드 성공 (메인 앱 + 테스트 프로젝트)
- [ ] 재고 100 / 주문 120 / 수율 0.5인 시료로 주문 접수 후 승인 → 생산 라인 메뉴에서 실 생산량이 `ceil(20/0.5) = 40`으로 표시된다
- [ ] 평균 생산시간이 짧은 시료(예: 0.01분)로 재고 부족 주문을 만들어 승인 → 필요 시간이 매우 짧게 계산됨을 확인
- [ ] 필요 시간이 지난 뒤(수 초 대기) 생산 라인 메뉴에 재진입 → 별도 조작 없이 해당 주문이 대기 목록/처리 중 화면에서 사라지고, "시료 목록"에서 재고가 실 생산량만큼(수율 재적용 없이) 늘어난 것을 확인
- [ ] "접수된 주문 목록"이 아닌 승인 이력에서 해당 주문 상태가 `CONFIRMED`로 바뀐 것을 확인 (생산 큐 목록에도 더 이상 안 보임)
- [ ] 완료 조건을 만족하기 전에 프로그램을 종료했다가, 필요 시간이 지난 뒤 재실행 → 재실행 직후(메뉴 진입 전) 자동으로 완료 처리(재고 반영, 상태 전환)가 이뤄지는지 확인
- [ ] 재고 부족 주문을 2건 이상 연속 승인해 큐에 쌓은 뒤, 첫 번째 완료 조건이 지나도록 대기 → 생산 라인 메뉴 재진입 시 두 번째 주문이 새 "현재 처리 중" 항목으로 바뀌고, 그 생산 시작 시각이 방금 head가 된 시각으로 기록되는지 확인 (FIFO 순서 유지)
- [ ] 생산 큐가 완료되어 늘어난 재고를 바탕으로, 동일 시료의 새 주문을 승인 시도 → 늘어난 재고가 즉시 반영되어 충분하면 `CONFIRMED`로 즉시 처리되는지 확인 (`HandleApproveOrder`의 `ProcessProductionQueue()` 선행 호출 검증)
- [ ] Phase 7에서 신규 필드 없이 생성된 기존 `PRODUCING` 주문(`data/orders.json`에 남아 있는 것)이 이번 변경 이후에도 정상적으로 로드되고, 최초 접근 시 실 생산량이 근사 계산되어 처리되는지 확인 (하위 호환)
- [ ] Phase 1~8의 시료/주문 등록·조회·검색·영속성·승인·거절·생산 큐 조회 기능이 이번 변경으로 깨지지 않았는지 재확인 (회귀 확인)

## 6. 단위 테스트 항목 (`Phase9Tests.cpp`, [[testing-setup.md]] 정책 반영)

- `TimeUtilTest.MinutesBetween_SameDay_ReturnsCorrectMinutes` — `"2026-07-15 10:00:00"` → `"2026-07-15 10:05:30"`이 5.5분으로 계산되는지
- `TimeUtilTest.MinutesBetween_AcrossMidnight_ReturnsCorrectMinutes` — 자정을 넘기는 두 시각 사이 차이도 정확히 계산되는지 (프로그램이 꺼진 채로 자정을 넘긴 뒤 재실행하는 시나리오에 대응)
- `OrderTest.RequiredProductionQuantity_DefaultsToMinusOne` — 신규 접수 생성자로 만든 주문의 초기값이 `-1`(미계산)인지
- `OrderTest.SetRequiredProductionQuantity_UpdatesValue` — 설정 후 조회 시 정확히 반영되는지
- `OrderTest.ProductionStartedAt_DefaultsToEmpty` — 초기값이 빈 문자열인지
- (순수 계산식 검증, `Sample`/`Order` 조합) `ProductionCalcTest.RequiredQuantity_ShortageDividedByYield_RoundsUp` — 부족분 20, 수율 0.5 → 실 생산량 40 (`ceil(20/0.5)`)이 되는지, 부족분이 수율로 나누어떨어지지 않는 경우(예: 부족분 21, 수율 0.5 → `ceil(42) = 42`)도 확인
- (제외) `AppController::ProcessProductionQueue()` 자체, `OrderRepository`/`SampleRepository` 파일 저장·재로드 왕복 — 콘솔 I/O 및 파일 I/O, 실제 벽시계 시간 흐름이 얽혀 있어 이번 Phase에서도 수동 테스트로만 확인한다 ([[testing-setup.md]] 원칙 유지)

## 7. 다음 Phase와의 인터페이스 고려사항

- Phase 10(출고 처리)은 `CONFIRMED` 상태 주문만 대상으로 하므로, 이번 Phase가 생산 완료 시 정확히 `CONFIRMED`로 전환해 두면 별도 연동 없이 그대로 동작한다.
- Phase 11(모니터링 — 주문량 확인)에서 상태별 집계를 낼 때 `requiredProductionQuantity`/`productionStartedAt`은 사용하지 않지만, 감사 목적으로 값이 남아 있으므로 필요하면 "이 주문이 생산 큐를 거쳤는지"를 사후에 구분할 수 있다.
- `Util/TimeUtil`은 이후 Phase(예: Phase 13 실시간 대시보드의 mtime 감지, Phase 14 더미 데이터 생성 시각 채번)에서도 재사용 가능한 범용 유틸로 설계했다.
