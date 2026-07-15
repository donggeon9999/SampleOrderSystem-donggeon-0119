# Phase 11 설계 — 모니터링: 주문량 확인

[[../PLAN.md]] Phase 11 범위에 대한 상세 설계. [[phase10.md]]까지 구현한 코드(출고 처리) 위에 얹는다.

## 1. 범위 확인

**포함**
- 메인 메뉴에 `[5] 모니터링` 신설 → 서브메뉴 `[1] 주문량 확인  [0] 뒤로`
- "주문량 확인": `RESERVED`/`PRODUCING`/`CONFIRMED`/`RELEASE` 4개 상태별로 건수와 목록을 표시한다.
- `REJECTED`는 집계에서 제외한다 (PLAN 명시 사항).

**제외 (다음 Phase 이후)**
- 재고량 확인 — Phase 12 (이때 "모니터링" 서브메뉴에 `[2] 재고량 확인`이 추가된다)
- 실시간 대시보드 — Phase 13

**변경/신규 파일**
- (수정) `Controller/AppController.h` / `.cpp` — `HandleMonitoringMenu()`, `HandleOrderVolumeMonitoring()` 추가, 메인 메뉴 분기에 `[5]` 연결
- (수정) `View/ConsoleView.h` / `.cpp` — 모니터링 서브메뉴, 상태별 그룹 출력 함수 추가
- (신규) `SampleOrderSystem-donggeon-0119.Tests/Phase11Tests.cpp`
- `Model`/`OrderRepository`는 변경 없음 (기존 `FindByStatus`로 충분)

## 2. 결정 사항 (Phase 6~10과 동일한 원칙, 별도 검토 없이 채택)

1. **모니터링은 서브메뉴로 구성**: PLAN.md가 "모니터링 → 주문량 확인"이라고 2단계로 표현하고 있고(Phase 7의 "생산 라인", Phase 10의 "출고 처리"와 달리 Phase 12에서 바로 두 번째 항목(재고량 확인)이 추가될 예정이므로), 이번에 미리 서브메뉴(`[1] 주문량 확인  [0] 뒤로`)로 만들어 Phase 12에서 자연스럽게 `[2]`를 추가한다. "주문" 서브메뉴와 동일한 구조를 재사용.
2. **상태별 표시 순서**: `RESERVED → PRODUCING → CONFIRMED → RELEASE` 순으로 고정 (접수 이후 처리 흐름 순서와 일치시켜 가독성 확보).
3. **표시 형식**: 상태마다 "[상태: X] (총 N건)" 헤더 + 기존 `PrintOrderTableHeader`/`PrintOrderRow` 표를 재사용해 목록을 보여준다 (건수 집계 따로, 전체 목록 요약 따로 만들지 않고 상태별 섹션 4개로 충분 — 과설계 방지).
4. **`REJECTED` 처리**: 화면에 아예 노출하지 않는다 (건수도, 목록도). 별도 안내 문구도 필요 없다 — PLAN이 "집계에서 제외"라고만 했지 "제외되었음을 알리라"고 하지 않았으므로 최소 구현.
5. **`ProcessProductionQueue()` 선행 호출**: 모니터링이 "현재 상태"를 보여주는 화면이므로, Phase 9~10과 동일하게 진입 시 먼저 호출해 방금 끝난 생산 건이 `CONFIRMED`로 반영된 최신값을 보여준다.

## 3. 설계 상세

### 3.1 `View/ConsoleView` 변경

```cpp
// ConsoleView.h

// 메인 메뉴 문구 변경: [1]~[4] 기존 + [5] 모니터링 [0] 종료

// 모니터링 서브 메뉴
void ShowMonitoringMenu();   // [1] 주문량 확인  [0] 뒤로
int ReadMonitoringMenuChoice();

// 주문량 확인 — 상태별 그룹 출력 (신규)
void ShowOrderStatusGroup(const std::string& statusLabel, const std::vector<const Order*>& orders);
```

```cpp
// ConsoleView.cpp
void ConsoleView::ShowMonitoringMenu()
{
    std::cout << "\n[모니터링]\n";
    std::cout << "[1] 주문량 확인  [0] 뒤로\n";
    std::cout << "선택 > ";
}

int ConsoleView::ReadMonitoringMenuChoice()
{
    return ReadMenuChoice();
}

void ConsoleView::ShowOrderStatusGroup(const std::string& statusLabel, const std::vector<const Order*>& orders)
{
    std::cout << "\n[상태: " << statusLabel << "] (총 " << orders.size() << "건)\n";
    if (orders.empty())
    {
        std::cout << "해당 상태의 주문이 없습니다.\n";
        return;
    }
    PrintOrderTableHeader();
    for (const auto* order : orders)
    {
        PrintOrderRow(*order);
    }
}
```

### 3.2 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleMonitoringMenu();
void HandleOrderVolumeMonitoring();
```

```cpp
// AppController.cpp

// Run()의 choice == 5 분기에서 HandleMonitoringMenu() 호출 추가

void AppController::HandleMonitoringMenu()
{
    while (true)
    {
        view.ShowMonitoringMenu();
        int choice = view.ReadMonitoringMenuChoice();

        if (choice == 1)      { HandleOrderVolumeMonitoring(); }
        else if (choice == 0) { return; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

void AppController::HandleOrderVolumeMonitoring()
{
    ProcessProductionQueue();

    view.ShowOrderStatusGroup("RESERVED", orderRepository.FindByStatus(OrderStatus::RESERVED));
    view.ShowOrderStatusGroup("PRODUCING", orderRepository.FindByStatus(OrderStatus::PRODUCING));
    view.ShowOrderStatusGroup("CONFIRMED", orderRepository.FindByStatus(OrderStatus::CONFIRMED));
    view.ShowOrderStatusGroup("RELEASE", orderRepository.FindByStatus(OrderStatus::RELEASE));
}
```

## 4. 예상 콘솔 화면

```
[1] 시료 관리
[2] 주문
[3] 생산 라인
[4] 출고 처리
[5] 모니터링
[0] 종료
선택 > 5

[모니터링]
[1] 주문량 확인  [0] 뒤로
선택 > 1

[상태: RESERVED] (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-005    S-001    고객A        5      RESERVED    2026-07-15 18:00:00

[상태: PRODUCING] (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-001    S-001    ag           100    PRODUCING   2026-07-15 16:22:49

[상태: CONFIRMED] (총 0건)
해당 상태의 주문이 없습니다.

[상태: RELEASE] (총 1건)
주문ID   시료ID   고객명       수량   상태        접수시각
O-900    S-001    test         1      RELEASE     2026-07-15 18:00:00
```
(`REJECTED` 상태인 O-002/O-003은 화면에 나타나지 않는다.)

## 5. 수동 테스트 체크리스트 (검증 시간 단축 — 핵심만 확인)

- [ ] 빌드 성공
- [ ] 여러 상태(RESERVED/PRODUCING/CONFIRMED/RELEASE/REJECTED)가 섞여 있는 상태에서 모니터링 진입 → 각 섹션의 건수/목록이 실제 데이터와 일치
- [ ] `REJECTED` 주문이 어느 섹션에도 나타나지 않는지 확인

## 6. 단위 테스트 항목 (`Phase11Tests.cpp`)

- `OrderRepositoryTest.FindByStatus_ExcludesRejectedWhenQueryingOtherStatuses` — `REJECTED` 주문이 `RESERVED`/`PRODUCING`/`CONFIRMED`/`RELEASE` 조회 결과 어디에도 포함되지 않는지 (기존 `FindByStatus` 동작 재확인 성격, Phase 11에서 이 보장이 중요해졌으므로 명시적으로 테스트)
- (제외) `AppController::HandleOrderVolumeMonitoring()`/`ConsoleView` 출력 — 콘솔 I/O라 수동 테스트로만 확인

## 7. 다음 Phase와의 인터페이스

- Phase 12(재고량 확인)는 이번에 만든 "모니터링" 서브메뉴에 `[2] 재고량 확인`을 추가하는 형태로 자연스럽게 확장된다.
