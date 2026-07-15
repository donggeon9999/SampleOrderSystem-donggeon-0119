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
