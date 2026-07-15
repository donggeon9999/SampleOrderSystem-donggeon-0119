# Phase 1 설계 — 프로젝트 골격 + 시료 등록/조회 (인메모리)

[[../PLAN.md]] Phase 1 범위에 대한 상세 설계. 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- `Model / View / Controller` 폴더 구조 생성 (ConsoleMVC PoC 이식)
- `Sample` 모델, `Order` 모델, `OrderStatus` enum 정의 (Order/OrderStatus는 자료구조만 — 메뉴에는 아직 연결하지 않음)
- 메인 메뉴 + "시료 관리 → 시료 등록 / 시료 조회" 메뉴
- 인메모리 `SampleRepository` (파일 저장은 Phase 3)

**제외 (다음 Phase에서 다룸)**
- 시료 검색 (Phase 2)
- JSON 파일 영속성 (Phase 3)
- 주문/승인/생산/출고/모니터링 전체 (Phase 4 이후)

**현재 저장소 상태**: `.vcxproj`에 소스 파일이 하나도 등록되어 있지 않은 빈 프로젝트 골격뿐이므로, 이번 Phase에서 폴더 구조와 `.vcxproj`/`.vcxproj.filters` 등록까지 함께 진행해야 한다.

## 2. 결정이 필요한 사항 (리뷰 요청)

구현 전에 아래 항목에 대해 확인 부탁드립니다.

1. **시료 등록 시 재고(stock) 입력 여부**
   PRD 4.2절의 "시료 등록" 속성 값은 `시료 ID, 이름, 평균 생산시간, 수율` 4가지만 명시되어 있고 재고는 없습니다. 반면 DataPersistence/DummyDataGenerator PoC는 등록 시 `stock`도 함께 입력받습니다.
   → **(A) 채택안**: 신규 등록 시 재고는 항상 `0`으로 시작 (신규 시료 타입이므로 아직 생산된 물량이 없다고 간주). 이후 재고는 생산 라인(Phase 9)을 통해서만 증가.
   (B) 대안: PoC와 동일하게 등록 시 초기 재고를 직접 입력받음.
2. **시료 ID 발급 방식**
   → **(A) 채택안**: `S-001`부터 자동 채번 (DummyDataGenerator 규칙과 동일, 중복/오타 방지).
   (B) 대안: 사용자가 직접 ID를 입력 (PRD 표에는 "시료 ID"가 속성 값으로 나열되어 있어 사용자 입력으로 해석될 여지도 있음).
3. **메인 메뉴 노출 범위**
   → **채택안**: 아직 구현되지 않은 메뉴 항목(주문/모니터링/생산라인/출고)은 이번 Phase에서는 메뉴에 노출하지 않는다. `[1] 시료 관리`, `[0] 종료`만 표시하고, 이후 Phase에서 구현될 때마다 항목을 추가한다. (미구현 기능 선택 시 오류 처리를 만드는 것보다, 실제로 동작하는 것만 보여주는 편이 "Phase마다 실행/확인 가능"이라는 원칙에 더 부합한다고 판단)

> 위 3가지는 특별한 의견이 없으면 채택안(A)로 진행합니다.

## 3. 폴더/파일 구조

```
SampleOrderSystem-donggeon-0119/
└─ SampleOrderSystem-donggeon-0119/
   ├─ Model/
   │  ├─ Sample.h / Sample.cpp
   │  ├─ SampleRepository.h / SampleRepository.cpp
   │  ├─ Order.h / Order.cpp
   │  └─ OrderStatus.h / OrderStatus.cpp
   ├─ View/
   │  └─ ConsoleView.h / ConsoleView.cpp
   ├─ Controller/
   │  └─ AppController.h / AppController.cpp
   └─ main.cpp
```

`.vcxproj` / `.vcxproj.filters`에 위 파일들을 `ClInclude`(.h) / `ClCompile`(.cpp) 항목으로 추가한다 (현재 두 파일 모두 항목이 비어 있음).

## 4. 도메인 모델 설계

### 4.1 `OrderStatus` (Model/OrderStatus.h)

```cpp
enum class OrderStatus
{
    RESERVED,
    REJECTED,
    PRODUCING,
    CONFIRMED,
    RELEASE   // PLAN.md 통일 규칙: RELEASED가 아닌 RELEASE 사용
};

const char* ToString(OrderStatus status);
OrderStatus OrderStatusFromString(const std::string& text);
```

Phase 1에서는 정의만 하고 실사용은 Phase 4~10에서 이루어진다.

### 4.2 `Sample` (Model/Sample.h)

PLAN.md의 필드명 통일 규칙(`avgProductionTimeMin`, `yieldRate`) 적용.

```cpp
class Sample
{
public:
    Sample(std::string id, std::string name, double avgProductionTimeMin, double yieldRate, int stock = 0);

    const std::string& GetId() const;
    const std::string& GetName() const;
    double GetAvgProductionTimeMin() const;
    double GetYieldRate() const;
    int GetStock() const;

    void AddStock(int amount);       // 생산 완료 시 재고 증가 (Phase 9에서 사용)
    bool RemoveStock(int amount);    // 주문 승인 시 재고 차감 (Phase 6에서 사용), 부족하면 false

private:
    std::string id;
    std::string name;
    double avgProductionTimeMin;
    double yieldRate;
    int stock;
};
```

**입력 검증 규칙** (등록 시 `AppController`에서 검증 후 생성)
- `name`: 공백만으로 이루어질 수 없음
- `avgProductionTimeMin`: 0보다 커야 함
- `yieldRate`: `0 < yieldRate ≤ 1.0`

### 4.3 `SampleRepository` (Model/SampleRepository.h)

Phase 1은 인메모리 `std::vector<Sample>` 기반. Phase 3에서 파일 저장 버전으로 교체될 때 **이 인터페이스(시그니처)는 그대로 유지**하고 내부 구현만 바뀌도록 설계한다 (Controller/View는 변경 없이 재사용 가능하게 하기 위함).

```cpp
class SampleRepository
{
public:
    // 성공 시 등록된 Sample에 대한 참조, 실패(중복 name 등)는 호출부에서 사전 검증 후 호출한다고 가정
    Sample& Add(const std::string& name, double avgProductionTimeMin, double yieldRate);

    const std::vector<Sample>& GetAll() const;
    Sample* FindById(const std::string& id);       // Phase 6 이후 재고 차감/증가 시 사용

private:
    std::vector<Sample> samples;
    int nextSampleNumber = 1;   // "S-001" 채번용
    std::string GenerateNextId();
};
```

- `FindByNameKeyword`(검색)는 Phase 2에서 이 클래스에 추가 예정 — Phase 1에는 포함하지 않음.

### 4.4 `Order` / (Model/Order.h) — 구조만 정의

```cpp
class Order
{
public:
    Order(std::string orderId, std::string sampleId, std::string customerName, int quantity);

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
    OrderStatus status = OrderStatus::RESERVED;
    std::string orderedAt;
};
```

Phase 1에서는 컴파일만 통과시키고(다른 코드에서 참조하지 않음), Phase 4에서 `OrderRepository`와 함께 실제로 사용한다.

## 5. View 설계 (View/ConsoleView.h)

콘솔 입출력만 담당하며 비즈니스 로직을 갖지 않는다 (ConsoleMVC 원칙 유지).

```cpp
class ConsoleView
{
public:
    // 메인 메뉴
    void ShowMainMenu();               // [1] 시료 관리   [0] 종료
    int ReadMenuChoice();

    // 시료 관리 서브 메뉴
    void ShowSampleMenu();             // [1] 시료 등록   [2] 시료 목록   [0] 뒤로
    int ReadSampleMenuChoice();

    // 시료 등록 입력
    std::string PromptSampleName();
    double PromptAvgProductionTimeMin();
    double PromptYieldRate();

    // 결과 출력
    void ShowSampleRegistered(const Sample& sample);
    void ShowSampleList(const std::vector<Sample>& samples);
    void ShowError(const std::string& message);
};
```

## 6. Controller 설계 (Controller/AppController.h)

```cpp
class AppController
{
public:
    AppController(SampleRepository& sampleRepository, ConsoleView& view);

    void Run();   // 메인 루프, 0 입력 시 종료

private:
    void HandleSampleMenu();
    void HandleRegisterSample();
    void HandleListSample();

    SampleRepository& sampleRepository;
    ConsoleView& view;
};
```

### 흐름 (의사코드)

```
Run():
  loop:
    view.ShowMainMenu()
    choice = view.ReadMenuChoice()
    if choice == 1: HandleSampleMenu()
    elif choice == 0: break
    else: view.ShowError("잘못된 선택")

HandleSampleMenu():
  loop:
    view.ShowSampleMenu()
    choice = view.ReadSampleMenuChoice()
    if choice == 1: HandleRegisterSample()
    elif choice == 2: HandleListSample()
    elif choice == 0: return
    else: view.ShowError("잘못된 선택")

HandleRegisterSample():
  name = view.PromptSampleName()
  avgTime = view.PromptAvgProductionTimeMin()
  yieldRate = view.PromptYieldRate()
  # 검증 실패 시 view.ShowError 후 재입력 또는 취소 (구현 시 확정)
  sample = sampleRepository.Add(name, avgTime, yieldRate)
  view.ShowSampleRegistered(sample)

HandleListSample():
  samples = sampleRepository.GetAll()
  view.ShowSampleList(samples)
```

## 7. main.cpp 설계

```cpp
int main()
{
    SampleRepository sampleRepository;
    ConsoleView view;
    AppController controller(sampleRepository, view);
    controller.Run();
    return 0;
}
```

## 8. 예상 콘솔 화면 (예시)

```
=====================================
 반도체 시료 생산주문관리 시스템
=====================================
[1] 시료 관리
[0] 종료
선택 > 1

[시료 관리]
[1] 시료 등록  [2] 시료 목록  [0] 뒤로
선택 > 1

시료명 > 실리콘 웨이퍼-8인치
평균 생산시간(min/ea) > 0.5
수율(0~1) > 0.92

등록 완료. ID: S-001, 재고: 0

선택 > 2

등록 시료 목록 (총 1종)
ID     이름                평균생산시간   수율    재고
S-001  실리콘 웨이퍼-8인치   0.5 min/ea    0.92    0 ea
```

## 9. 수동 테스트 체크리스트 ([[../PLAN.md]] Phase 1 항목 확장)

- [ ] 빌드: `msbuild SampleOrderSystem-donggeon-0119.sln /p:Configuration=Debug /p:Platform=x64` 성공
- [ ] 실행 후 메인 메뉴에 `[1] 시료 관리`, `[0] 종료`만 보인다
- [ ] 시료 등록 시 이름/평균생산시간/수율을 순서대로 입력받는다
- [ ] 등록 완료 시 자동 발급된 ID(`S-001`)와 초기 재고(0)가 표시된다
- [ ] 시료 목록에서 방금 등록한 시료가 보인다
- [ ] 서로 다른 시료 2~3건을 추가 등록 → 목록에 `S-002`, `S-003` 순으로 누적된다
- [ ] 잘못된 값 입력(예: 수율에 `1.5` 또는 문자열) 시 오류 메시지가 나오고 프로그램이 죽지 않는다
- [ ] `[0]`으로 서브 메뉴 → 메인 메뉴 → 종료까지 정상적으로 빠져나온다

## 10. 다음 Phase와의 인터페이스 고려사항

- `SampleRepository`의 public 메서드 시그니처(`Add`, `GetAll`, `FindById`)는 Phase 2(검색 메서드 추가)·Phase 3(파일 저장으로 내부 구현 교체) 모두에서 그대로 유지되도록 설계했다. Phase 3에서는 이 클래스 내부만 `data/samples.json` 기반으로 바뀌고 `AppController`/`ConsoleView`는 수정이 필요 없어야 한다.
- `Order`/`OrderStatus`는 이번 Phase에서 필드명을 확정해두므로, Phase 4에서 `OrderRepository`를 추가할 때 재정의 없이 그대로 사용한다.
