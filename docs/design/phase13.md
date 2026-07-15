# Phase 13 설계 — 실시간 대시보드 (파일 변경 감지)

[[../PLAN.md]] Phase 13 범위에 대한 상세 설계. [[phase12.md]]까지 구현한 코드(모니터링 — 주문량/재고량 확인) 위에 얹는다.

## 1. 범위 확인

**포함**
- "모니터링" 서브메뉴에 `[3] 실시간 대시보드` 추가 (Phase 12에서 예고한 확장 — "이번 모니터링 집계 로직을 그대로 재사용하면서 파일 변경 감지 후 자동 재조회하는 화면으로 확장").
- `data/samples.json`, `data/orders.json`의 **마지막 수정 시각(mtime)**을 주기적으로 검사해, 외부(다른 프로세스/향후 Phase 14 더미 데이터 생성기)에서 파일이 바뀌면 자동으로 재로드하고 화면을 다시 그린다.
- 사용자가 아무 키나 누르면 대시보드를 종료하고 모니터링 서브메뉴로 돌아간다.

**제외 (다음 Phase 이후)**
- 더미 데이터 생성 도구 — Phase 14

**변경/신규 파일**
- (신규) `Util/FileWatcher.h` / `.cpp` — 파일 mtime 변경 감지 (DataMonitor PoC의 `DataStore` 감지 로직을 최소 형태로 이식)
- (수정) `Model/SampleRepository.h` / `.cpp`, `Model/OrderRepository.h` / `.cpp` — `GetFilePath()`, `Reload()` 공개 메서드 추가
- (수정) `Controller/AppController.h` / `.cpp` — `HandleRealtimeDashboard()` 추가, `HandleStockLevelMonitoring()`의 계산 로직을 `BuildStockLevelRows()`로 추출해 재사용, 모니터링 서브메뉴 분기에 `[3]` 연결
- (수정) `View/ConsoleView.h` / `.cpp` — 대시보드 시작/종료/새로고침 헤더 출력 함수 추가
- (신규) `SampleOrderSystem-donggeon-0119.Tests/Phase13Tests.cpp` — `FileWatcher` 순수 로직 테스트
- `.vcxproj`/`.vcxproj.filters` — 메인 앱·테스트 프로젝트 양쪽에 `Util/FileWatcher.*` 등록

## 2. 결정 사항 (Phase 6~12와 동일한 원칙, 별도 검토 없이 채택)

1. **변경 감지는 mtime 비교로 한다** (내용 해시 비교 등은 하지 않음). `std::filesystem::last_write_time()`을 최초 확인 시점의 기준값으로 저장해두고, 이후 호출마다 현재 값과 다르면 "변경됨"으로 판정하고 기준값을 갱신한다. **최초 호출은 항상 "변경 없음"으로 취급**해 기준선만 세운다 (대시보드 진입 직후 불필요한 재로드가 한 번 더 발생하지 않도록).
2. **재로드는 리포지토리가 이미 로드 시점에 쓰던 `Load()`/`RecoverNext*NumberFromLoadedData()`를 그대로 재사용**한다. `SampleRepository`/`OrderRepository`에 `void Reload()`(둘 다 호출)와 `const std::filesystem::path& GetFilePath() const`(감시 대상 경로를 `AppController`가 알 수 있도록)를 공개 메서드로 추가한다. 새로운 파싱/복구 로직을 만들지 않는다 (Phase 3~5에서 이미 검증된 로직 재사용).
3. **폴링 주기는 1초**로 한다 (PoC `DataMonitor`가 "1초 주기로 자동 새로고침"했다는 조사 결과와 동일하게 맞춤). `std::this_thread::sleep_for`를 사용하고(`<thread>`/`<chrono>`), `Sleep()`/`<windows.h>`는 쓰지 않는다 — 코드베이스 전역에서 이미 `(std::max)`처럼 `windows.h` 매크로 충돌을 피하는 관례가 있으므로, 굳이 `windows.h`를 새로 끌어들이지 않는 표준 라이브러리 방식을 택한다.
4. **종료 방법**: 키 입력을 논블로킹으로 감지해야 하므로 MSVC 전용 `<conio.h>`의 `_kbhit()`/`_getch()`를 사용한다 (이미 Windows 콘솔 앱, v143 툴셋 고정이라 이식성 문제가 없음). 사용자가 어떤 키든 누르면 즉시 대시보드를 종료한다 — 특정 키(`0`, `q` 등)로 제한하지 않는다 (PLAN에 종료 키 지정이 없고, "아무 키나"가 가장 단순).
5. **화면 갱신 방식**: 화면을 지우지(clear) 않고, 매 새로고침마다 "===== 대시보드 갱신 (타임스탬프) =====" 구분선을 출력한 뒤 기존 Phase 11/12 뷰 함수(`ShowOrderStatusGroup` ×4, `ShowStockLevelReport`)를 그대로 호출해 이어서 출력한다. `system("cls")` 같은 플랫폼 종속 화면 지우기는 쓰지 않는다 (이식성/사이드이펙트 우려, 로그처럼 누적되어도 기능 검증에는 문제 없음).
6. **재고량 확인 계산 로직 재사용**: Phase 12의 `HandleStockLevelMonitoring()` 안에 있던 "대기 수량 계산 → 판정" 루프를 `std::vector<StockLevelInfo> BuildStockLevelRows()`라는 private 메서드로 추출한다. `HandleStockLevelMonitoring()`은 `view.ShowStockLevelReport(BuildStockLevelRows())`로 바뀌고, 대시보드도 동일 메서드를 호출해 로직 중복을 없앤다.
7. **`ProcessProductionQueue()` 호출**: 대시보드 최초 진입 시 1회, 그리고 파일 변경이 감지되어 재로드할 때마다 호출해 생산 큐 상태도 항상 최신으로 반영한다.

## 3. 설계 상세

### 3.1 `Util/FileWatcher` (신규)

```cpp
// Util/FileWatcher.h
#pragma once
#include <filesystem>

// 파일의 마지막 수정 시각(mtime)을 기준으로 변경 여부를 감지하는 최소 유틸리티.
class FileWatcher
{
public:
    explicit FileWatcher(std::filesystem::path filePath);

    // 마지막 확인 이후 파일이 변경되었으면 true (내부 기준 시각도 갱신한다).
    // 최초 호출은 항상 false를 반환한다 (기준선 설정으로 취급).
    bool HasChanged();

private:
    std::filesystem::path filePath;
    std::filesystem::file_time_type lastWriteTime{};
    bool hasBaseline = false;
};
```

```cpp
// Util/FileWatcher.cpp
#include "FileWatcher.h"

FileWatcher::FileWatcher(std::filesystem::path filePath)
    : filePath(std::move(filePath))
{
}

bool FileWatcher::HasChanged()
{
    if (!std::filesystem::exists(filePath))
    {
        return false;
    }

    auto currentWriteTime = std::filesystem::last_write_time(filePath);

    if (!hasBaseline)
    {
        lastWriteTime = currentWriteTime;
        hasBaseline = true;
        return false;
    }

    if (currentWriteTime != lastWriteTime)
    {
        lastWriteTime = currentWriteTime;
        return true;
    }
    return false;
}
```

### 3.2 `Model/SampleRepository`, `Model/OrderRepository` 변경

```cpp
// 두 리포지토리 공통 패턴 (SampleRepository 기준 예시)
// .h에 추가
const std::filesystem::path& GetFilePath() const;
void Reload();

// .cpp에 추가
const std::filesystem::path& SampleRepository::GetFilePath() const
{
    return filePath;
}

void SampleRepository::Reload()
{
    Load();
    RecoverNextSampleNumberFromLoadedData();
}
```
`OrderRepository`도 동일하게 `GetFilePath()`/`Reload()`(내부에서 `Load()` + `RecoverNextOrderNumberFromLoadedData()`)를 추가한다.

### 3.3 `Controller/AppController` 변경

```cpp
// AppController.h에 추가
void HandleRealtimeDashboard();

// private 헬퍼로 추출 (기존 HandleStockLevelMonitoring 로직 이동)
std::vector<StockLevelInfo> BuildStockLevelRows();
void RenderMonitoringSnapshot(); // 상태별 그룹 4개 + 재고량 표를 함께 출력
```

```cpp
// AppController.cpp
#include "../Util/FileWatcher.h"
#include <chrono>
#include <thread>
#include <conio.h>

void AppController::HandleMonitoringMenu()
{
    while (true)
    {
        view.ShowMonitoringMenu();
        int choice = view.ReadMonitoringMenuChoice();

        if (choice == 1)      { HandleOrderVolumeMonitoring(); }
        else if (choice == 2) { HandleStockLevelMonitoring(); }
        else if (choice == 3) { HandleRealtimeDashboard(); }
        else if (choice == 0) { return; }
        else                  { view.ShowError("잘못된 선택입니다."); }
    }
}

std::vector<StockLevelInfo> AppController::BuildStockLevelRows()
{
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
    return rows;
}

void AppController::HandleStockLevelMonitoring()
{
    ProcessProductionQueue();
    view.ShowStockLevelReport(BuildStockLevelRows());
}

void AppController::RenderMonitoringSnapshot()
{
    view.ShowOrderStatusGroup("RESERVED", orderRepository.FindByStatus(OrderStatus::RESERVED));
    view.ShowOrderStatusGroup("PRODUCING", orderRepository.FindByStatus(OrderStatus::PRODUCING));
    view.ShowOrderStatusGroup("CONFIRMED", orderRepository.FindByStatus(OrderStatus::CONFIRMED));
    view.ShowOrderStatusGroup("RELEASE", orderRepository.FindByStatus(OrderStatus::RELEASE));
    view.ShowStockLevelReport(BuildStockLevelRows());
}

void AppController::HandleRealtimeDashboard()
{
    FileWatcher sampleWatcher(sampleRepository.GetFilePath());
    FileWatcher orderWatcher(orderRepository.GetFilePath());
    sampleWatcher.HasChanged(); // 기준선 설정
    orderWatcher.HasChanged();  // 기준선 설정

    view.ShowDashboardStarted();
    ProcessProductionQueue();
    view.ShowDashboardRefreshed(TimeUtil::NowTimestamp());
    RenderMonitoringSnapshot();

    while (true)
    {
        if (_kbhit())
        {
            _getch();
            break;
        }

        bool sampleChanged = sampleWatcher.HasChanged();
        bool orderChanged = orderWatcher.HasChanged();
        if (sampleChanged || orderChanged)
        {
            sampleRepository.Reload();
            orderRepository.Reload();
            ProcessProductionQueue();
            view.ShowDashboardRefreshed(TimeUtil::NowTimestamp());
            RenderMonitoringSnapshot();
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    view.ShowDashboardStopped();
}
```

### 3.4 `View/ConsoleView` 변경

```cpp
// ConsoleView.h

// 모니터링 서브 메뉴 문구 변경: [1] 주문량 확인  [2] 재고량 확인  [3] 실시간 대시보드  [0] 뒤로

void ShowDashboardStarted();
void ShowDashboardRefreshed(const std::string& timestamp);
void ShowDashboardStopped();
```

```cpp
// ConsoleView.cpp
void ConsoleView::ShowDashboardStarted()
{
    std::cout << "\n실시간 대시보드를 시작합니다. (아무 키나 누르면 종료)\n";
}

void ConsoleView::ShowDashboardRefreshed(const std::string& timestamp)
{
    std::cout << "\n===== 대시보드 갱신 (" << timestamp << ") =====\n";
}

void ConsoleView::ShowDashboardStopped()
{
    std::cout << "\n실시간 대시보드를 종료합니다.\n";
}
```

## 4. 예상 콘솔 화면

```
[모니터링]
[1] 주문량 확인  [2] 재고량 확인  [3] 실시간 대시보드  [0] 뒤로
선택 > 3

실시간 대시보드를 시작합니다. (아무 키나 누르면 종료)

===== 대시보드 갱신 (2026-07-15 21:00:00) =====
[상태: RESERVED] (총 0건)
...
재고량 확인 (총 2종)
...

(외부에서 data/samples.json 또는 data/orders.json이 변경되면 약 1초 이내 자동으로)

===== 대시보드 갱신 (2026-07-15 21:00:07) =====
[상태: RESERVED] (총 1건)
...

(아무 키나 누르면)
실시간 대시보드를 종료합니다.

[모니터링]
[1] 주문량 확인  [2] 재고량 확인  [3] 실시간 대시보드  [0] 뒤로
선택 >
```

## 5. 수동/자동 테스트 체크리스트 (검증 시간 단축)

- [ ] 빌드 성공
- [ ] 대시보드 진입 직후 현재 데이터로 1회 렌더링되는지 확인
- [ ] (자동화) 대시보드를 백그라운드로 띄운 채 `data/orders.json`을 외부에서 직접 수정 → 약 1~2초 내 자동으로 다시 렌더링되는지 표준출력으로 확인 후 프로세스 종료
- [ ] 키 입력 시 대시보드가 종료되고 모니터링 메뉴로 복귀하는지 확인 (대화형으로 짧게 1회만)

## 6. 단위 테스트 항목 (`Phase13Tests.cpp`)

- `FileWatcherTest.FirstCall_AlwaysReturnsFalse` — 최초 호출은 파일이 실제로 존재해도 "변경 없음"으로 처리되는지
- `FileWatcherTest.NoModification_ReturnsFalse` — 파일을 건드리지 않으면 두 번째 호출도 `false`
- `FileWatcherTest.AfterModification_ReturnsTrueOnce` — 파일 내용을 바꾼 뒤 호출하면 `true`, 그 다음 호출(변경 없음)은 다시 `false`
- `FileWatcherTest.MissingFile_ReturnsFalse` — 존재하지 않는 파일 경로는 항상 `false` (예외 없이 방어적으로 처리)
- (제외) `AppController::HandleRealtimeDashboard()` 자체 — 콘솔 I/O + 실제 폴링 루프가 얽혀 있어 자동화 스모크 테스트(5절)로만 확인

## 7. 다음 Phase와의 인터페이스

- Phase 14(더미 데이터 생성 도구)가 대량의 시료/주문을 생성해 `data/*.json`을 변경하면, 이번에 만든 대시보드가 그 변경을 자동으로 감지해 화면에 반영하는지 검증하는 좋은 시나리오가 된다 (PLAN.md 13절 수동 테스트 시나리오 2번에 이미 명시됨).
