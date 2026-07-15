# 단위 테스트 인프라 설계 — gtest/gmock 도입 (Phase 7부터 병행)

`docs/PLAN.md` "주의사항"에 추가된 "unit test는 gmock/gtest로 진행한다"는 결정에 따라, Phase 15를 기다리지 않고 **Phase 7부터** 각 Phase의 순수 로직에 대해 gtest/gmock 단위 테스트를 병행 작성하기로 한다 (Phase 15는 "새로 작성"이 아니라 "그동안 쌓인 테스트를 점검/보완"하는 역할로 성격이 바뀐다). 리뷰 후 확정되면 이 설계대로 인프라를 구성한다.

## 1. 범위 확인

**포함**
- 새 테스트 프로젝트(`SampleOrderSystem-donggeon-0119.Tests.vcxproj`)를 솔루션에 추가
- vcpkg 매니페스트 모드로 gtest(gmock 포함)를 받아오도록 구성 (Visual Studio 2022에 번들로 포함된 vcpkg 사용 — 별도 설치 불필요)
- Phase 7부터: 각 Phase 설계 문서에 "단위 테스트 항목" 절을 추가해 순수 로직(검증 규칙, 상태 전이, 계산식)을 gtest 케이스로 명세하고 구현

**제외**
- 콘솔 수동 테스트를 대체하지 않는다 — CLAUDE.md의 "각 Phase 종료 시 사람이 직접 실행/조작해 확인" 원칙은 그대로 유지되고, 단위 테스트는 **보완적**으로 추가된다.
- View/Controller의 콘솔 입출력 자체는 테스트 대상에서 제외 (표준입출력을 다루는 얇은 계층이라 단위 테스트 실익이 적음). 대신 `Model`(도메인 로직, 상태 전이, 계산식), `Util`(JSON 직렬화/역직렬화 round-trip)을 우선 테스트한다.

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **테스트 프로젝트를 별도 `.vcxproj`로 추가하는 것이 CLAUDE.md의 "최종 산출물은 단일 `.vcxproj` 프로젝트" 원칙에 위배되지 않는지**
   → CLAUDE.md의 해당 문구는 "PoC 재활용 정책"에서 **서브모듈/서브트리를 쓰지 않는 이유**로 적힌 것이며, 실제 배포 산출물(콘솔 앱)이 여러 개로 쪼개지지 않는다는 의미다. 테스트 프로젝트는 배포 산출물이 아닌 개발 도구이므로 이 원칙과 무관하다고 해석해 별도 `.vcxproj` 추가를 채택한다.
   (확인 필요: 이 해석에 이견이 없는지)

2. **메인 로직을 테스트에서 재사용하는 방법**
   현재 메인 프로젝트는 정적 라이브러리로 분리되어 있지 않고 통째로 실행 파일이다.
   → **채택안**: 메인 프로젝트를 라이브러리로 리팩터링하지 않고, 테스트 프로젝트가 `Model/*.cpp`, `Util/*.cpp`를 **`main.cpp`만 제외하고 직접 `ClCompile Include`** 한다 (상대 경로로 `..\SampleOrderSystem-donggeon-0119\Model\Sample.cpp` 등을 참조). 헤더 include 경로도 동일하게 상대 경로로 잡는다.
   (대안) 메인 프로젝트를 `lib`(로직) + `exe`(진입점) 두 프로젝트로 쪼개는 방법 — 더 정석적이지만 지금 구조를 크게 바꿔야 하므로, "최소 변경" 원칙에 따라 이번에는 채택하지 않는다. Phase 16(클린코드 정리)에서 재검토 여지를 남겨둔다.

3. **gtest/gmock 설치 방식**
   → **채택안**: vcpkg **매니페스트 모드**를 사용한다. 저장소 루트에 `vcpkg.json`(의존성: `gtest`)을 추가하고, 테스트 프로젝트의 vcxproj에 `<VcpkgEnableManifest>true</VcpkgEnableManifest>`를 설정한다. Visual Studio 2022에 내장된 vcpkg(`VC\vcpkg\vcpkg.exe`)가 빌드 시점에 자동으로 패키지를 내려받아 별도의 vcpkg 설치/환경변수 설정이 필요 없다.
   (단, 최초 빌드 시 인터넷 연결이 필요하다 — 오프라인 환경이면 이 방식은 불가능하므로 사전 확인 필요)

4. **테스트 실행 방식**
   → **채택안**: 테스트 프로젝트는 콘솔 실행 파일(`ConfigurationType=Application`)로 빌드하고, gtest의 기본 콘솔 러너를 그대로 사용한다. `docs/PLAN.md` Phase 15의 "실행 방법"(테스트 실행 파일을 콘솔에서 직접 실행)과 그대로 맞아떨어진다. Visual Studio의 Test Explorer 연동(어댑터 설치 등)은 이번 범위에서 제외 — 최소 구성으로 시작한다.

5. **Phase 7 이후 설계 문서 포맷 변경**
   → **채택안**: `docs/design/phaseN.md`의 "수동 테스트 체크리스트" 절 다음에 "단위 테스트 항목" 절을 신설해, 그 Phase에서 새로 추가되는 순수 로직(예: Phase 7의 "부족분 계산", Phase 9의 "실 생산량/총 생산 시간 계산식")에 대한 gtest 케이스 목록을 명세한다. 콘솔 UI/파일 I/O가 섞인 부분은 여전히 수동 테스트로만 확인한다.

> 위 5가지는 특별한 의견이 없으면 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 솔루션/프로젝트 구조

```
SampleOrderSystem-donggeon-0119/
├─ SampleOrderSystem-donggeon-0119.sln          (테스트 프로젝트 추가)
├─ vcpkg.json                                    (신규: gtest 의존성 매니페스트)
├─ SampleOrderSystem-donggeon-0119/              (기존 메인 앱, 변경 없음)
│  └─ ...
└─ SampleOrderSystem-donggeon-0119.Tests/        (신규)
   ├─ SampleOrderSystem-donggeon-0119.Tests.vcxproj
   ├─ SampleOrderSystem-donggeon-0119.Tests.vcxproj.filters
   └─ (테스트 소스, Phase별로 추가)
      ├─ SampleTests.cpp        (예: Phase 1~3 관련, 최초 셋업 시 뼈대만)
      └─ ...
```

### 3.2 `vcpkg.json` (신규, 저장소 루트)

```json
{
  "name": "sample-order-system-donggeon-0119",
  "version": "1.0.0",
  "dependencies": [
    "gtest"
  ]
}
```

### 3.3 테스트 프로젝트 핵심 설정 (`SampleOrderSystem-donggeon-0119.Tests.vcxproj`)

- `ConfigurationType`: `Application` (Debug/Release × x64만 — Win32는 메인 앱만 유지하고 테스트는 x64로 한정해 구성 단순화)
- `<VcpkgEnableManifest>true</VcpkgEnableManifest>`
- 링크 라이브러리: `GTest::gtest`, `GTest::gtest_main`, `GTest::gmock` (vcpkg가 제공하는 CMake/props 통합을 vcxproj에서 사용하거나, vcpkg classic 방식의 `<AdditionalDependencies>`로 명시 — 구현 시 vcpkg 버전에 맞춰 확정)
- `AdditionalIncludeDirectories`에 `..\SampleOrderSystem-donggeon-0119` 추가 (메인 프로젝트의 헤더를 `#include "Model/Sample.h"` 형태로 그대로 참조하기 위함)
- `ClCompile Include`: 메인 프로젝트의 `Model\*.cpp`, `Util\*.cpp`를 상대 경로로 포함 (`main.cpp`, `Controller\*`, `View\*`는 제외 — 콘솔 I/O 계층이라 테스트 대상 아님)

### 3.4 초기 뼈대 테스트 (도입 시점에 최소 1개 작성해 파이프라인 동작 확인)

```cpp
// SampleOrderSystem-donggeon-0119.Tests/SampleTests.cpp
#include <gtest/gtest.h>
#include "Model/Sample.h"

TEST(SampleTest, RemoveStock_InsufficientStock_ReturnsFalseAndDoesNotChangeStock)
{
    Sample sample("S-001", "테스트", 1.0, 0.9, 10);
    EXPECT_FALSE(sample.RemoveStock(20));
    EXPECT_EQ(sample.GetStock(), 10);
}

TEST(SampleTest, RemoveStock_SufficientStock_DeductsStock)
{
    Sample sample("S-001", "테스트", 1.0, 0.9, 10);
    EXPECT_TRUE(sample.RemoveStock(10));
    EXPECT_EQ(sample.GetStock(), 0);
}
```

이 뼈대 테스트는 인프라(빌드/실행/PASS 출력)가 실제로 동작하는지 확인하는 용도이며, Phase 1~6에 대한 **소급 테스트 전체 작성은 이번 인프라 구축 범위에 포함하지 않는다** (필요하면 별도로 논의).

## 4. Phase 7부터의 워크플로우 변화

- Phase 7(재고 부족 → 생산 큐 등록) 설계 문서부터 "단위 테스트 항목" 절이 추가된다. 예: "부족분 계산(`주문수량 - 재고`)이 음수가 되지 않는지", "생산 큐가 `orderedAt` 오름차순으로 정렬되는지" 등.
- 매 Phase 완료 기준은 기존과 동일하게 **콘솔 수동 테스트 통과**가 우선이며, 단위 테스트는 그 로직이 향후 회귀 없이 유지되는지 보장하는 안전망 역할을 한다.
- 빌드 시 메인 앱(`SampleOrderSystem-donggeon-0119.vcxproj`)과 테스트 프로젝트(`SampleOrderSystem-donggeon-0119.Tests.vcxproj`)를 **둘 다** 빌드해 확인한다.

## 5. 확인 체크리스트 (인프라 구축 완료 기준)

- [ ] `vcpkg.json` 추가 후 솔루션 빌드 시 vcpkg가 gtest/gmock을 자동으로 받아온다 (최초 1회는 네트워크 필요)
- [ ] 테스트 프로젝트가 메인 프로젝트의 `Model/Util` 소스를 정상적으로 include/compile 한다
- [ ] 뼈대 테스트(`SampleTest`) 2건이 모두 PASS로 출력된다
- [ ] 뼈대 테스트 중 하나를 의도적으로 깨뜨려(예: `EXPECT_EQ` 값 변경) FAIL로 바뀌는지 확인 후 원복 (테스트가 실제 검증력을 갖는지 확인)
- [ ] 메인 앱 빌드/실행에는 아무 영향이 없는지 확인 (회귀 없음)
