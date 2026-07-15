# PLAN.md — PoC 활용 및 개발 계획

이 문서는 `[미션1] PoC 개발` 단계에서 만든 4개 개별 PoC 저장소를 `SampleOrderSystem-donggeon-0119`(본 프로젝트)에 어떻게 흡수·확장할지에 대한 Phase 별 계획이다. [[PRD.md]]의 기능 명세를 구현 목표로 삼는다.

## 개발 원칙

- **모든 Phase는 종료 시점에 빌드된 콘솔 애플리케이션을 사람이 직접 실행하고, 메뉴를 조작해 해당 Phase에서 추가된 기능을 눈으로 확인할 수 있어야 한다.** 다음 Phase로 넘어가기 전 이 확인(수동 테스트)을 통과해야 한다.
- 각 Phase는 이전 Phase가 만든 실행 파일 위에 기능을 하나씩 얹는 방식으로 진행한다(하나의 Phase = 하나의 관찰 가능한 증분).
- 일정(소요 시간) 산정은 하지 않는다.
- 각 Phase 항목에 활용하는 PoC 저장소를 명시한다.

## PoC 자산 조사 결과

| PoC | 핵심 산출물 | 이번 프로젝트에서의 재활용 지점 |
|---|---|---|
| [ConsoleMVC](https://github.com/donggeon9999/ConsoleMVC-donggeon-0119.git) | `Model/View/Controller` 계층 분리, `AppController`에 이미 시료 관리·주문 생성·주문 승인/거절·모니터링·출고 메뉴 흐름이 스켈레톤으로 구현됨 | **전체 아키텍처의 뼈대(스켈레톤)**로 채택. 단, 영속성이 없고(인메모리) 생산 라인(PRODUCING 큐) 기능이 없음 |
| [DataPersistence](https://github.com/donggeon9999/DataPersistence-donggeon-0119.git) | `Sample`에 대한 JSON 파일 기반 CRUD (`SampleRepository` + `JsonUtil`, 외부 라이브러리 없는 자체 JSON 파서) | **영속성 계층의 기준 패턴**으로 채택. `Order`용 Repository/JsonUtil은 없으므로 같은 패턴으로 신규 작성 필요 |
| [DataMonitor](https://github.com/donggeon9999/DataMonitor-donggeon-0119.git) | `data/samples.json`, `data/orders.json`을 읽어 1초 주기로 자동 새로고침하는 읽기 전용 실시간 대시보드(`DataStore`가 파일 mtime 변경 감지) | **모니터링 메뉴**의 구현체로 그대로 흡수. `DataStore`의 "파일 변경 감지 후 재로드" 패턴은 메인 시스템에도 유용 |
| [DummyDataGenerator](https://github.com/donggeon9999/DummyDataGenerator-donggeon-0119.git) | 무작위 시료/주문 더미 데이터 생성 + `Database`(연결 추상화) + CSV 기반 Repository | **더미 데이터 생성 로직(무작위 값 규칙)**은 그대로 재활용. 단 저장 포맷이 CSV이므로 최종 영속성 포맷(JSON)에 맞춰 Repository 계층만 교체 |

### 발견된 불일치 사항 (Phase 1에서 반드시 통일)

PoC들이 개별 저장소로 독립 개발되어 아래와 같은 이름/값 불일치가 존재한다. 통합 전에 하나의 기준으로 맞춰야 한다.

- **주문 상태 값**: `RELEASE`(DataMonitor, PRD 표기) vs `RELEASED`(ConsoleMVC, DummyDataGenerator) → PRD 3장 표에 맞춰 **`RELEASE`로 통일**
- **시료 필드명**: `avgProcessMinutes`(ConsoleMVC) / `avgProductionTimeMin`(DataPersistence, DummyDataGenerator) / `avgProdTimeMin`(DataMonitor), `yieldRate` vs `yield` → **`avgProductionTimeMin`, `yieldRate`로 통일**
- **주문 필드명**: `customerName`(ConsoleMVC, DummyDataGenerator) vs `customer`(DataMonitor), `quantity`(ConsoleMVC, DummyDataGenerator) vs `qty`(DataMonitor), `orderedAt`(DummyDataGenerator) vs `createdAt`(DataMonitor) → **`customerName`, `quantity`, `orderedAt`로 통일**
- **영속성 포맷**: DataPersistence/DataMonitor는 JSON, DummyDataGenerator는 CSV(`Database`+`CsvUtil`) → **JSON으로 통일**하고 DummyDataGenerator의 `Database`/Repository 계층만 JSON 버전으로 교체

## Phase 목록 한눈에 보기

| Phase | 제목 | 실행 후 눈으로 확인할 것 |
|---|---|---|
| 1 | 프로젝트 골격 + 시료 등록/조회 (인메모리) | 메뉴에서 시료를 등록하고 목록에 나타나는지 확인 |
| 2 | 시료 검색 | 등록한 시료를 이름으로 검색해 나오는지 확인 |
| 3 | 시료 데이터 JSON 영속성 | 프로그램을 껐다 켜도 등록한 시료가 유지되는지 확인 |
| 4 | 주문 접수 (RESERVED, 인메모리) | 주문을 넣으면 `RESERVED` 상태로 목록에 나타나는지 확인 |
| 5 | 주문 데이터 JSON 영속성 | 프로그램을 껐다 켜도 접수한 주문이 유지되는지 확인 |
| 6 | 주문 승인 — 재고 충분 케이스 | 재고가 충분한 주문을 승인하면 `CONFIRMED`로 바뀌고 재고가 차감되는지 확인 |
| 7 | 주문 승인 — 재고 부족 케이스 & 생산 큐 등록 | 재고 부족 주문을 승인하면 `PRODUCING`으로 바뀌고 생산 큐에 쌓이는지 확인 |
| 8 | 주문 거절 | 주문을 거절하면 `REJECTED`로 바뀌고 모니터링에서 빠지는지 확인 |
| 9 | 생산 라인 처리 (FIFO) | 생산 큐 항목이 순서대로 처리되어 `PRODUCING → CONFIRMED`로 바뀌고 재고가 늘어나는지 확인 |
| 10 | 출고 처리 | `CONFIRMED` 주문을 출고하면 `RELEASE`로 바뀌는지 확인 |
| 11 | 모니터링 — 주문량 확인 | 상태별 주문 건수가 실제 데이터와 일치하는지 확인 |
| 12 | 모니터링 — 재고량 확인 | 시료별 재고 상태(여유/부족/고갈)가 규칙대로 표기되는지 확인 |
| 13 | 실시간 대시보드 (파일 변경 감지) | 데이터 파일을 외부에서 바꿨을 때 화면이 자동 갱신되는지 확인 |
| 14 | 더미 데이터 생성 도구 통합 | 더미 데이터 생성 메뉴 실행 후 시료/주문이 대량으로 채워지는지 확인 |
| 15 | 단위 테스트 작성 | 테스트 실행 결과가 전부 통과(PASS)하는지 확인 |
| 16 | 클린코드 정리 및 커밋 이력 정리 | 빌드/모든 수동 시나리오/테스트가 이전과 동일하게 통과하는지 재확인 |

---

## 주의사항
- 프로그램 실행 및 종료 여부 상관 없이 진행중인 생산라인 처리는 항상 처리 되어야 함.


## Phase 1 — 프로젝트 골격 + 시료 등록/조회 (인메모리)

**활용 PoC**: ConsoleMVC

**구현 범위**
- `Model/`, `View/`, `Controller/` 폴더 구조 생성 (ConsoleMVC 이식)
- 불일치 사항에서 확정한 필드명으로 `Sample`, `Order`, `OrderStatus` 정의 (Order는 구조만, 아직 메뉴 미연결 가능)
- 메인 메뉴 및 "시료 관리 → 시료 등록 / 시료 조회" 메뉴 구현 (인메모리 `SampleRepository`)

**실행 방법**
```powershell
msbuild SampleOrderSystem-donggeon-0119.sln /p:Configuration=Debug /p:Platform=x64
```
빌드된 실행 파일을 콘솔에서 직접 실행한다.

**수동 테스트 시나리오**
1. 메인 메뉴에서 `[1] 시료 관리` 선택
2. `시료 등록` 선택 후 시료 ID/이름/평균 생산시간/수율을 입력
3. `시료 조회` 선택 → 방금 등록한 시료가 목록에 나타나는지 확인
4. 서로 다른 시료를 2~3건 더 등록해 목록에 누적되는지 확인

**완료 기준**: 프로그램 실행 중에는 등록한 시료가 정상적으로 조회된다 (재실행 시 유지는 Phase 3에서 확인).

---

## Phase 2 — 시료 검색

**활용 PoC**: ConsoleMVC

**구현 범위**
- "시료 관리 → 시료 검색" 메뉴 구현 (이름 키워드 검색)

**실행 방법**: Phase 1과 동일하게 빌드/실행

**수동 테스트 시나리오**
1. Phase 1에서 등록한 시료 중 하나의 이름 일부만 입력해 검색
2. 일치하는 시료만 결과에 나타나는지 확인
3. 존재하지 않는 키워드로 검색 시 "결과 없음"류의 안내가 나오는지 확인

**완료 기준**: 부분 문자열 검색이 정확히 동작한다.

---

## Phase 3 — 시료 데이터 JSON 영속성

**활용 PoC**: DataPersistence

**구현 범위**
- `DataPersistence`의 `JsonUtil`/`SampleRepository` 패턴을 이식하여 `data/samples.json`에 저장·로드
- Phase 1의 인메모리 `SampleRepository`를 파일 기반으로 교체 (Create 시 즉시 저장)

**실행 방법**: 빌드 후 실행 파일이 위치한 폴더 기준 `data/samples.json` 생성 확인

**수동 테스트 시나리오**
1. 시료 2건 등록 후 프로그램 종료
2. `data/samples.json` 파일이 생성되고 내용에 등록한 시료가 있는지 텍스트 에디터로 확인
3. 프로그램을 다시 실행해 "시료 조회" → 종료 전 등록한 시료가 그대로 남아있는지 확인
4. 추가로 1건을 더 등록 후 재실행 → 총 3건이 유지되는지 확인

**완료 기준**: 프로그램을 재시작해도 등록된 시료 데이터가 유지된다.

---

## Phase 4 — 주문 접수 (RESERVED, 인메모리)

**활용 PoC**: ConsoleMVC (주문 생성 메뉴 흐름)

**구현 범위**
- "시료 주문" 메뉴 구현: 시료 ID / 고객명 / 주문 수량 입력 → 주문 생성
- 생성된 주문은 인메모리 `OrderRepository`에 `RESERVED` 상태로 저장
- "주문 승인/거절" 메뉴에서 `RESERVED` 목록 조회까지만 구현 (승인/거절 로직은 Phase 6~8)

**수동 테스트 시나리오**
1. Phase 3에서 만든 시료 ID로 주문 생성 (고객명, 수량 입력)
2. "주문 승인/거절" 메뉴 진입 시 방금 만든 주문이 `RESERVED` 상태로 목록에 보이는지 확인
3. 존재하지 않는 시료 ID로 주문 시 적절한 오류 메시지가 나오는지 확인

**완료 기준**: 주문 접수 시 `RESERVED` 상태로 정확히 기록되고 목록에서 확인 가능하다.

---

## Phase 5 — 주문 데이터 JSON 영속성

**활용 PoC**: DataPersistence (패턴 확장, Order는 신규 구현)

**구현 범위**
- DataPersistence의 JSON CRUD 패턴을 참고해 `OrderRepository`/`OrderJsonUtil`을 신규 작성, `data/orders.json` 연동
- Phase 4의 인메모리 `OrderRepository`를 파일 기반으로 교체

**수동 테스트 시나리오**
1. 주문 1~2건 접수 후 프로그램 종료
2. `data/orders.json`에 주문이 저장되었는지 확인
3. 재실행 후 "주문 승인/거절" 목록에서 종료 전 주문이 그대로 보이는지 확인

**완료 기준**: 프로그램을 재시작해도 접수된 주문 데이터가 유지된다.

---

## Phase 6 — 주문 승인: 재고 충분 케이스

**활용 PoC**: 신규 로직 (ConsoleMVC 메뉴 골격 위에 구현)

**구현 범위**
- "주문 승인/거절 → 승인" 처리 중 **재고가 주문 수량 이상인 경우**: 재고 차감 후 주문 상태를 `CONFIRMED`로 전환

**수동 테스트 시나리오**
1. 재고가 충분한 시료로 주문 접수 (예: 재고 100, 주문 수량 10)
2. 해당 주문 승인 실행
3. 주문 상태가 `CONFIRMED`로 바뀌었는지 확인
4. 시료 조회에서 재고가 주문 수량만큼 줄었는지 확인 (100 → 90)

**완료 기준**: 재고 충분 시 즉시 `CONFIRMED` 전환과 재고 차감이 정확히 동작한다.

---

## Phase 7 — 주문 승인: 재고 부족 케이스 & 생산 큐 등록

**활용 PoC**: 신규 로직

**구현 범위**
- 승인 처리 중 **재고가 주문 수량보다 부족한 경우**: 주문 상태를 `PRODUCING`으로 전환하고 생산 큐(FIFO)에 등록
- "생산 라인" 메뉴에 대기 큐 목록만 우선 표시 (실제 생산 진행은 Phase 9)

**수동 테스트 시나리오**
1. 재고보다 많은 수량으로 주문 접수 (예: 재고 5, 주문 수량 50)
2. 해당 주문 승인 실행 → 상태가 `PRODUCING`으로 바뀌는지 확인
3. "생산 라인" 메뉴에서 해당 주문이 대기 큐에 나타나는지 확인
4. 재고 부족 주문을 2건 이상 연속 승인해 큐에 순서대로(FIFO) 쌓이는지 확인

**완료 기준**: 재고 부족 시 `PRODUCING` 전환과 생산 큐 등록이 정확히 동작한다.

---

## Phase 8 — 주문 거절

**활용 PoC**: ConsoleMVC (메뉴 골격)

**구현 범위**
- "주문 승인/거절 → 거절" 처리: 즉시 `REJECTED`로 전환

**수동 테스트 시나리오**
1. `RESERVED` 상태 주문 하나를 거절 처리
2. 주문 상태가 `REJECTED`로 바뀌는지 확인
3. (Phase 11 모니터링 구현 후 재확인 예정) `REJECTED` 주문이 이후 모니터링 집계에서 제외되는지 확인할 수 있도록 상태만 우선 반영

**완료 기준**: 거절 처리 시 `REJECTED` 전환이 정확히 동작한다.

---

## Phase 9 — 생산 라인 처리 (FIFO)

**활용 PoC**: 신규 로직 (DummyDataGenerator/ConsoleMVC에는 없는 본 프로젝트 핵심 로직)

**구현 범위**
- 생산 큐에서 선입선출(FIFO)로 항목을 꺼내 생산 진행
- 실 생산량 `ceil(부족분 / 수율)`, 총 생산 시간 `평균 생산시간 * 실 생산량` 계산
- 생산 완료 시: 재고에 실 생산량 반영, 해당 주문 상태 `PRODUCING → CONFIRMED` 전환
- "생산 라인" 메뉴에서 현재 처리 중 항목 + 대기 큐를 함께 표시

**수동 테스트 시나리오**
1. Phase 7에서 만든 `PRODUCING` 주문에 대해 생산 처리를 실행(또는 진행 커맨드 입력)
2. 생산 라인 메뉴에서 실 생산량/총 생산 시간이 계산식대로 표시되는지 확인
3. 생산 완료 후 해당 주문 상태가 `CONFIRMED`로 바뀌는지 확인
4. 시료 조회에서 재고가 실 생산량만큼 증가했는지 확인
5. 여러 건이 큐에 있을 때 먼저 등록한 주문부터 처리되는지(FIFO) 확인

**완료 기준**: 생산 큐 처리 순서, 실 생산량/시간 계산, 상태 전환, 재고 반영이 모두 계산식대로 동작한다.

---

## Phase 10 — 출고 처리

**활용 PoC**: ConsoleMVC (메뉴 골격)

**구현 범위**
- "출고 처리" 메뉴: `CONFIRMED` 상태 주문 목록 표시 → 특정 주문 출고 실행 → `RELEASE`로 전환

**수동 테스트 시나리오**
1. `CONFIRMED` 상태 주문(재고 충분 승인 건 또는 생산 완료 건)에 대해 출고 처리 실행
2. 주문 상태가 `RELEASE`로 바뀌는지 확인
3. 출고 처리 메뉴의 대상 목록에서 해당 주문이 사라지는지 확인 (이미 출고되었으므로)

**완료 기준**: `CONFIRMED → RELEASE` 전환이 정확히 동작한다.

---

## Phase 11 — 모니터링: 주문량 확인

**활용 PoC**: DataMonitor (집계 로직 이식)

**구현 범위**
- "모니터링 → 주문량 확인" 메뉴: 상태별(`RESERVED`/`CONFIRMED`/`PRODUCING`/`RELEASE`) 건수 및 목록 표시
- `REJECTED`는 집계에서 제외

**수동 테스트 시나리오**
1. 지금까지 만든 여러 상태의 주문들(RESERVED/CONFIRMED/PRODUCING/RELEASE/REJECTED 각 1건 이상)이 있는 상태에서 모니터링 진입
2. 상태별 건수가 실제 주문 데이터와 일치하는지 하나씩 대조
3. `REJECTED` 주문이 집계에 포함되지 않는지 확인

**완료 기준**: 상태별 집계가 정확하고 `REJECTED` 제외 규칙이 지켜진다.

---

## Phase 12 — 모니터링: 재고량 확인

**활용 PoC**: DataMonitor (판정 기준식 이식)

**구현 범위**
- "모니터링 → 재고량 확인" 메뉴: 시료별 재고 수량과 여유/부족/고갈 상태 표시
- 판정 기준: 대기 수량 = `RESERVED + CONFIRMED + PRODUCING` 상태 주문 수량 합
  - 여유: 재고 ≥ 대기 수량 / 부족: 0 < 재고 < 대기 수량 / 고갈: 재고 == 0

**수동 테스트 시나리오**
1. 특정 시료에 대해 대기 수량보다 재고가 많은 상태를 만들고 → "여유"로 표기되는지 확인
2. 같은 시료의 재고를 줄이거나 대기 수량을 늘려 "부족"으로 바뀌는지 확인
3. 재고를 0으로 만든 시료가 "고갈"로 표기되는지 확인

**완료 기준**: 여유/부족/고갈 판정이 기준식대로 정확히 표기된다.

---

## Phase 13 — 실시간 대시보드 (파일 변경 감지)

**활용 PoC**: DataMonitor (`DataStore` mtime 감지 로직 이식)

**구현 범위**
- `data/samples.json`, `data/orders.json`의 마지막 수정 시각을 주기적으로 검사해 변경 시 자동 재로드하는 대시보드 화면 추가

**수동 테스트 시나리오**
1. 대시보드 화면을 띄운 채로 대기
2. 별도로 실행한 프로그램 인스턴스(또는 Phase 14의 더미 데이터 생성 도구)에서 주문/시료 데이터를 변경
3. 대시보드 화면이 별도 조작 없이 자동으로 최신 내용으로 갱신되는지 확인

**완료 기준**: 외부에서 데이터 파일이 바뀌면 대시보드가 자동으로 갱신된다.

---

## Phase 14 — 더미 데이터 생성 도구 통합

**활용 PoC**: DummyDataGenerator (생성 규칙 재사용, 저장 계층은 JSON으로 교체)

**구현 범위**
- DummyDataGenerator의 무작위 생성 규칙(시료명 후보군, 수치 범위, 주문번호 채번 규칙 등)을 메뉴로 이식
- 저장 계층을 CSV(`Database`/`CsvUtil`)에서 Phase 3·5에서 만든 JSON Repository로 교체
- 메인 메뉴 또는 별도 실행 옵션에 "더미 데이터 생성" 항목 추가

**수동 테스트 시나리오**
1. 더미 데이터 생성 메뉴에서 시료 5건, 주문 10건 생성 요청
2. 시료 조회 / 주문 승인·거절 목록에서 생성된 더미 데이터가 실제로 늘어났는지 확인
3. 프로그램 재실행 후에도 생성된 더미 데이터가 유지되는지 확인 (JSON 영속성 재확인)

**완료 기준**: 더미 데이터가 요청한 개수만큼 생성되어 JSON 저장소에 반영된다.

---

## Phase 15 — 단위 테스트 작성

**구현 범위**
- 상태 전이 로직(`RESERVED→REJECTED/CONFIRMED/PRODUCING`, `PRODUCING→CONFIRMED`, `CONFIRMED→RELEASE`) 단위 테스트
- 실 생산량/총 생산 시간 계산식, 재고 여유/부족/고갈 판정식 단위 테스트
- JSON 영속성 계층 저장/재로드 왕복(round-trip) 테스트

**실행 방법**: 테스트 프로젝트(또는 테스트 실행 파일)를 빌드해 콘솔에서 직접 실행

**수동 테스트 시나리오**
1. 테스트 실행 커맨드를 실행
2. 모든 테스트 케이스가 PASS로 출력되는지 확인
3. 의도적으로 로직을 깨뜨려(예: 판정 기준 임시 변경) 테스트가 FAIL로 바뀌는지 확인 후 원복 — 테스트가 실제로 검증력을 갖는지 확인하는 절차

**완료 기준**: 핵심 로직에 대한 테스트가 모두 통과하며, 실패를 탐지할 수 있음이 확인된다.

---

## Phase 16 — 클린코드 정리 및 커밋 이력 정리

**구현 범위**
- 4개 PoC에서 이식한 코드의 네이밍/구조 일관성 재검토
- Phase 단위로 나뉜 작업을 의미 있는 커밋으로 재정리
- `CLAUDE.md`, `PRD.md`, `PLAN.md` 최신화

**수동 테스트 시나리오**
1. 리팩터링 후 전체 빌드 재실행
2. Phase 1~14의 수동 테스트 시나리오를 처음부터 다시 훑으며 회귀(regression) 여부 확인
3. Phase 15의 단위 테스트 재실행 → 모두 PASS 확인

**완료 기준**: 리팩터링 이후에도 모든 기능과 테스트가 이전과 동일하게 동작한다.

---

## 참고: 최종 폴더 구조(안)

```
SampleOrderSystem-donggeon-0119/
├─ data/
│  ├─ samples.json
│  └─ orders.json
├─ SampleOrderSystem-donggeon-0119/
│  ├─ Model/          # Sample, Order, OrderStatus (ConsoleMVC 이식 + 필드명 통일)
│  ├─ Repository/      # SampleRepository, OrderRepository (DataPersistence 패턴 확장, JSON)
│  ├─ Production/       # 생산 큐(FIFO), 생산 로직 (신규)
│  ├─ Monitor/          # DataStore, 대시보드 View (DataMonitor 이식)
│  ├─ DummyData/        # 더미 데이터 생성기 (DummyDataGenerator 이식, JSON 연동)
│  ├─ View/             # 콘솔 출력
│  ├─ Controller/       # AppController (ConsoleMVC 확장)
│  └─ main.cpp
└─ docs/
   ├─ PRD.md
   └─ PLAN.md
```
