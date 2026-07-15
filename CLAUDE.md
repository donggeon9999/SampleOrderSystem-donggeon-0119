# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project overview

이 저장소는 **반도체 시료 생산주문관리 시스템**(가상 회사 "S-Semi")을 구현하는 C++ Windows 콘솔 애플리케이션이다. 요구사항은 `docs/PRD.md`에, 단계별 개발 계획은 `docs/PLAN.md`에, 각 Phase의 상세 설계는 `docs/design/phaseN.md`에 정리되어 있다. 코드를 작성하기 전에 반드시 이 문서들을 먼저 확인한다.

- 소스: `SampleOrderSystem-donggeon-0119.sln` / `SampleOrderSystem-donggeon-0119/SampleOrderSystem-donggeon-0119.vcxproj`
- MSBuild 기반 C++ Console Application, v143 툴셋, `Debug`/`Release` × `Win32`/`x64`
- 새 소스 파일을 추가할 때는 `.vcxproj`와 `.vcxproj.filters`에 `ClCompile`/`ClInclude` 항목을 반드시 함께 등록해야 한다 (SDK 스타일 프로젝트가 아니므로 자동 포함되지 않음).

## 개발 방식 — Phase 단위 진행

`docs/PLAN.md`에 정의된 16개 Phase를 순서대로 구현한다. **각 Phase는 종료 시점에 빌드한 콘솔 앱을 사람이 직접 실행/조작해 해당 Phase에서 추가된 기능을 눈으로 확인할 수 있어야 한다** — 이것이 다음 Phase로 넘어가는 조건이다. 구현 전에는 `docs/design/phaseN.md`에 설계를 먼저 작성해 리뷰를 받는다(예: `docs/design/phase1.md`).



## PoC 재활용 정책

`[미션1] PoC 개발`에서 만든 4개 개별 저장소를 코드 이식(복사 후 어댑트) 방식으로 흡수한다 (서브모듈/서브트리 사용 안 함, 최종 산출물은 단일 `.vcxproj` 프로젝트이므로).

| PoC | 재활용 지점 |
|---|---|
| ConsoleMVC | Model/View/Controller 계층 분리 뼈대, `AppController`의 메뉴 흐름 |
| DataPersistence | `Sample`용 JSON 파일 CRUD 패턴(`JsonUtil`+`SampleRepository`) → `Order`까지 동일 패턴으로 확장 |
| DataMonitor | `data/*.json` 변경 감지(mtime) 후 자동 재로드하는 모니터링/실시간 대시보드 로직 |
| DummyDataGenerator | 무작위 더미 데이터 생성 규칙 (저장 계층은 CSV가 아닌 JSON으로 교체해서 사용) |

## 도메인 모델 통일 규칙 (여러 PoC 간 필드명이 서로 달라 아래로 확정함)

- **주문 상태**: `OrderStatus` = `RESERVED | REJECTED | PRODUCING | CONFIRMED | RELEASE` — `RELEASED`가 아니라 **`RELEASE`**를 사용한다 (PRD 표기 기준).
- **Sample 필드명**: `avgProductionTimeMin`(평균 생산시간), `yieldRate`(수율), `stock`(재고) — `avgProcessMinutes`/`avgProdTimeMin`/`yield` 등의 변형을 쓰지 않는다.
- **Order 필드명**: `orderId`, `sampleId`, `customerName`, `quantity`, `status`, `orderedAt` — `customer`/`qty`/`createdAt` 등의 변형을 쓰지 않는다.
- **영속성 포맷**: JSON으로 통일 (`data/samples.json`, `data/orders.json`). DummyDataGenerator PoC의 CSV(`Database`+`CsvUtil`) 계층은 이식하지 않고 JSON Repository로 교체한다.

## Phase 1 설계 확정 사항 (`docs/design/phase1.md`)

- **시료 등록 시 재고는 항상 0으로 시작**한다. PRD의 "시료 등록" 속성 값에는 재고가 포함되어 있지 않으며, 신규 시료 타입은 아직 생산된 물량이 없다고 보기 때문이다. 재고는 이후 생산 라인(Phase 9)을 통해서만 증가한다.
- **시료 ID는 `S-001`부터 자동 채번**한다 (DummyDataGenerator 규칙과 동일). 사용자가 직접 ID를 입력하지 않는다.
- **메인 메뉴에는 실제로 구현된 기능만 노출**한다. 아직 구현되지 않은 메뉴 항목(주문/모니터링/생산라인/출고 등)은 해당 Phase가 완료되기 전까지 메뉴에 표시하지 않는다.
- `SampleRepository`의 public 인터페이스(`Add`, `GetAll`, `FindById`)는 Phase 3에서 파일 기반 구현으로 교체될 때도 시그니처를 그대로 유지한다 — `Controller`/`View`가 영향받지 않도록 하기 위함이다.

## Phase 2 설계 확정 사항 (`docs/design/phase2.md`)

- **시료 검색은 대소문자 구분 없이 부분 일치(substring, case-insensitive)** 로 동작한다. 한글 이름뿐 아니라 `GaN`, `SiC` 같은 영문 표기도 있으므로 대소문자를 무시한다.
- **검색 결과가 없는 것은 오류가 아니라 정상 상황**이다. `ShowError`가 아니라 "검색 결과가 없습니다."라는 안내만 보여준다.
- **빈 키워드 검색은 별도로 막지 않는다** — 모든 이름이 빈 문자열을 포함하므로 결과적으로 전체 목록과 동일하게 나온다.
- `SampleRepository::FindByNameKeyword`는 조회 전용이므로 `FindById`(비-const, 재고 변경용)와 달리 **`const Sample*`를 반환**해 데이터를 바꾸지 않는다는 의도를 코드로 드러낸다.
- `ConsoleView`의 표 출력 로직은 `PrintSampleTableHeader`/`PrintSampleRow` private 헬퍼로 분리해 시료 목록과 검색 결과가 동일한 표 포맷을 공유한다.

## Phase 3 설계 확정 사항 (`docs/design/phase3.md`)

- **데이터 파일 위치는 저장소 루트의 `data/` 폴더로 확정**한다. 실행 파일(`x64/Debug/*.exe`)의 작업 디렉터리에서 상위로 올라가며 `.sln` 파일이 있는 폴더(저장소 루트)를 찾아 그 아래 `data/`를 사용한다(`DataPathResolver::ResolveDataDirectory`). 루트를 못 찾으면 현재 작업 디렉터리 아래 `data/`로 대체한다. 실행 파일 바로 옆에 두는 방식은 빌드 구성(Debug/Release, x64/Win32)마다 데이터가 분리되고 이후 모니터링(Phase 13)·더미 데이터 생성(Phase 14)과 데이터를 공유하기 어려워 채택하지 않았다.
- **JSON 파일이 없으면(최초 실행) 오류가 아니라 빈 목록으로 시작**하고, 첫 등록 시 파일이 새로 생성된다. **JSON이 손상된 경우** 콘솔에 경고를 출력하고 빈 목록으로 계속 진행한다 — 단, 이 상태에서 등록을 진행하면 손상된 원본 파일이 새 내용으로 덮어써진다(PoC 범위에서는 백업/복구를 다루지 않음).
- **시료 ID 자동 채번은 로드된 데이터의 최대 번호+1부터 이어간다.** 재시작 후에도 `S-001`처럼 과거에 쓰인 번호가 재사용되지 않도록 로드 시점에 `nextSampleNumber`를 복구한다.
- `SampleRepository`의 public 시그니처(`Add`, `GetAll`, `FindById`, `FindByNameKeyword`)는 파일 기반으로 바뀐 뒤에도 유지되어 `Controller`/`View`는 변경하지 않는다. `Util/DataPathResolver`와 JSON 직렬화 패턴(`Util/SampleJsonUtil`)은 Phase 5(Order 영속성)·Phase 13(모니터링)·Phase 14(더미 데이터)에서도 동일하게 재사용한다.

## Phase 4 설계 확정 사항 (`docs/design/phase4.md`)

- **주문 ID는 `O-001`부터 자동 채번**한다. `Sample`의 `S-001` 채번 규칙과 동일한 패턴(`OrderRepository` 내부 `nextOrderNumber`)을 따르며, 사용자가 직접 입력하지 않는다.
- **`OrderRepository`는 이번 Phase에서 인메모리로 구현**한다 (파일 영속성은 Phase 5). Phase 5에서 파일 기반으로 교체될 때도 public 시그니처(`Add`, `GetAll`, `FindByStatus`)는 그대로 유지해 `Controller`/`View`가 영향받지 않도록 한다 — `SampleRepository`가 Phase 1→3에서 거친 것과 동일한 경로.
- **존재하지 않는 시료 ID로 주문 시도 시**: `AppController`가 `sampleRepository.FindById(sampleId)`로 먼저 존재를 확인하고, 없으면 오류 메시지를 띄운 뒤 주문을 생성하지 않는다.
- **주문 수량은 0 이하이면 오류 처리**한다. 재고와 비교하는 검증(재고 부족 판단)은 하지 않는다 — 이는 Phase 6~7(승인 처리)의 책임이며 Phase 4는 접수만 담당한다.
- **고객명은 빈 문자열이면 오류 처리**한다 (시료명 검증과 동일한 패턴).
- **"주문 승인/거절" 메뉴는 이번 Phase에서 목록 조회까지만 노출**한다. 메인 메뉴에는 통합된 `[2] 주문`만 추가하고, 하위 서브메뉴에는 `[1] 주문 접수`, `[2] 접수된 주문 목록`만 표시한다 — "메인 메뉴에는 실제로 구현된 기능만 노출한다"는 원칙에 따라 승인/거절 항목은 해당 로직이 만들어지는 Phase 6/8에서 추가한다.
- `FindByStatus(OrderStatus)`는 조회 전용이므로 `const Order*`를 반환한다 (`SampleRepository::FindByNameKeyword`와 동일한 의도).

## Phase 5 설계 확정 사항 (`docs/design/phase5.md`)

- **`Order`에는 두 종류의 생성자가 공존**한다: 기존 4-인자 생성자(`orderId`/`sampleId`/`customerName`/`quantity`)는 신규 주문 접수 전용으로 항상 `status = RESERVED`, `orderedAt = 현재시각`으로 초기화한다. **JSON 로드(재구성) 전용**으로 6-인자 생성자(`status`/`orderedAt`을 추가로 받음)를 사용해, 파일에 저장되어 있던 상태와 접수시각을 그대로 복원한다 (덮어쓰지 않는다).
- **`OrderRepository`는 `SampleRepository`와 완전히 동일한 파일 영속성 패턴**을 따른다: `explicit OrderRepository(std::filesystem::path filePath)` 생성자, `Load()`/`Save()` 분리, `Add()` 직후 즉시 저장, 로드된 데이터의 최대 주문번호+1부터 채번 복구(`RecoverNextOrderNumberFromLoadedData`).
- **데이터 파일 위치는 `data/orders.json`**이며 `Util/DataPathResolver::ResolveDataDirectory()`를 그대로 재사용한다. 파일이 없으면 빈 목록으로 시작, 손상된 경우 경고 출력 후 빈 목록으로 진행한다 (Phase 3의 `samples.json` 정책과 동일 — 백업/복구는 다루지 않음).
- **`Util/OrderJsonUtil`은 `Util/SampleJsonUtil`과 동일한 스타일**(외부 라이브러리 없는 수제 파서/직렬화기, 고정 스키마)로 작성한다. `status` 필드는 문자열로 저장하며 기존 `OrderStatus.h`의 `ToString`/`OrderStatusFromString`을 그대로 재사용한다 (별도 변환 로직을 새로 만들지 않는다).
- **상태를 변경하는 로직(Phase 6~8의 승인/거절)이 추가될 때는 반드시 `Save()`를 다시 호출**해 파일에 반영해야 한다 — `Add()`의 즉시-저장 원칙을 상태 변경에도 동일하게 적용한다.

## Phase 6 설계 확정 사항 (`docs/design/phase6.md`)

- **`SampleRepository::Save()`, `OrderRepository::Save()`는 `public`으로 노출**한다. `FindById`가 원래 "재고 차감/상태 변경용으로 포인터를 반환한다"는 의도로 설계되어 있었으므로(Phase 1), `Controller`가 포인터로 값을 직접 바꾼 뒤 명시적으로 `Save()`를 호출하는 방식을 채택한다 (변경+저장을 캡슐화한 전용 메서드를 별도로 만들지 않음 — 과설계로 판단).
- **`OrderRepository`에 `Order* FindById(const std::string& orderId)`를 추가**한다. `SampleRepository::FindById`와 동일한 패턴(비-const, 상태 변경용)이다.
- **주문 승인 대상은 목록을 먼저 보여준 뒤 주문ID를 타이핑으로 직접 입력**받는다 (번호 선택 방식이 아니라, 기존 `PromptSampleIdForOrder()`와 동일한 ID 직접 입력 패턴).
- **재고가 부족하면**: `Sample::RemoveStock(quantity)`가 반환하는 `false`를 그대로 활용해 재고/주문 상태를 변경하지 않고 오류 메시지만 띄운다 ("생산 큐 등록 기능은 Phase 7에서 지원됩니다"). **이 분기는 Phase 7에서 생산 큐 등록 + `PRODUCING` 전환 로직으로 통째로 교체될 예정**이다.
- **이미 처리된 주문(= `RESERVED`가 아닌 주문) 또는 존재하지 않는 주문ID로 승인 시도 시**: "이미 처리되었거나 존재하지 않는 주문입니다." 오류로 통합 처리한다 (사용자 입장에서 둘 다 "지금 승인할 수 없는 주문"이라는 점이 동일하기 때문).
- 시료를 찾을 수 없는 경우(이론상 도달하지 않음 — 시료 삭제 기능 없음)도 방어적으로 오류 처리한다.

## Phase 7 설계 확정 사항 (`docs/design/phase7.md`)

- **재고 부족 시 승인 처리**: `Sample::RemoveStock`이 `false`를 반환하면(Phase 6까지는 오류만 띄웠던 분기) 재고는 변경하지 않은 채 주문 상태를 `RESERVED → PRODUCING`으로 전환하고 즉시 `Save()`한다.
- **생산 큐는 별도 파일/스키마로 관리하지 않는다.** `data/orders.json`에 저장된 `PRODUCING` 상태 주문들을 조회 시점마다 `orderedAt` 오름차순(FIFO)으로 정렬해 그때그때 구성한다 — `OrderRepository::GetProductionQueue()`가 `FindByStatus(PRODUCING)` 결과를 `orderedAt` 문자열 비교로 `stable_sort`해 반환한다. 이 방식은 프로그램을 껐다 켜도 큐 순서가 그대로 복원되게 한다.
- **재고 충분/부족 케이스의 결과 출력은 별도 함수로 분리**한다: `ShowOrderApproved`(재고 충분 → `CONFIRMED`)와 `ShowOrderProducing`(재고 부족 → `PRODUCING`)를 구분해 사용자에게 서로 다른 상태 전환임을 명확히 알린다.
- **"생산 라인" 메뉴는 서브메뉴 없이 메인 메뉴 `[3]`에서 곧바로 대기 큐 목록만 출력**하고 메인 메뉴로 복귀한다 (`시료 조회`와 동일한 "조회 후 즉시 복귀" 패턴). 큐 목록 표는 기존 `PrintOrderTableHeader`/`PrintOrderRow`를 그대로 재사용해 주문 목록과 포맷을 공유한다. Phase 9에서 "현재 처리 중" 화면이 추가되면 그때 서브메뉴로 확장한다.
- **Phase 7 완료 후 추가 개발 없이 사용자가 직접 검토한다.** 검토가 끝나기 전까지 Phase 8 이후 작업을 임의로 진행하지 않는다.
