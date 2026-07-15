# Phase 3 설계 — 시료 데이터 JSON 영속성

[[../PLAN.md]] Phase 3 범위에 대한 상세 설계. [[phase2.md]]까지 구현한 코드 위에 얹는다. 아래 결정 사항은 리뷰를 거쳐 확정되었으며, 이 설계대로 구현한다.

## 1. 범위 확인

**포함**
- DataPersistence PoC의 `JsonUtil` + `SampleRepository`(파일 CRUD) 패턴을 이식
- `SampleRepository`의 내부 저장소를 인메모리 `vector`에서 **파일(`data/samples.json`) 기반**으로 교체
- 등록(`Add`) 시 즉시 파일에 저장, 프로그램 시작 시 파일에서 로드

**제외 (다음 Phase 이후)**
- Order 관련 영속성 (Phase 5)
- 주문/승인/생산/출고/모니터링

**변경/신규 파일**
- (신규) `Util/SampleJsonUtil.h` / `.cpp` — Sample 목록 ↔ JSON 문자열 변환
- (신규) `Util/DataPathResolver.h` / `.cpp` — `data/` 디렉터리 경로를 찾아내는 유틸리티
- (수정) `Model/SampleRepository.h` / `.cpp` — 파일 로드/저장 추가, 기존 public 시그니처(`Add`, `GetAll`, `FindById`, `FindByNameKeyword`)는 유지
- (수정) `main.cpp` — 데이터 경로를 계산해 `SampleRepository`를 생성
- `.vcxproj` / `.vcxproj.filters`에 신규 파일 2쌍 등록 필요

## 2. 결정 사항 (확정)

### 2.1 `data/samples.json`을 어디에 둘 것인가 (확정)

현재 빌드 결과물은 `SampleOrderSystem-donggeon-0119/x64/Debug/SampleOrderSystem-donggeon-0119.exe`에 생성된다. 즉 실행 파일은 **저장소 루트에서 두 단계 아래** 폴더에 있다. [[../PLAN.md]]의 "최종 폴더 구조(안)"에는 `data/`가 저장소 루트(`.sln`이 있는 위치)에 있는 것으로 그려져 있고, 이는 이후 Phase 13(모니터링 대시보드)과 Phase 14(더미 데이터 생성)에서 **같은 `data/` 폴더를 여러 실행 파일이 공유**해야 한다는 전제와도 맞다.

- **(A) 확정 — 상위 탐색 방식**: 실행 파일의 현재 작업 디렉터리에서 시작해 상위 폴더로 올라가며 `.sln` 파일이 있는 폴더(저장소 루트)를 찾고, 그 폴더 아래 `data/`를 사용한다. 저장소 루트를 못 찾으면 현재 작업 디렉터리 아래 `data/`로 대체(fallback)한다. (DataMonitor PoC가 쓰던 "상위로 탐색" 방식과 동일한 아이디어)
- (B) 기각 — 실행 파일 바로 옆: DataPersistence PoC처럼 실행 파일과 같은 폴더에 `data/`를 생성하는 방식은, `Debug`/`Release`/`x64`/`Win32` 조합마다 별도의 `data/` 폴더가 생겨 빌드 구성을 바꾸면 이전 데이터가 안 보이고 추후 모니터링 도구와 데이터를 공유하기 어려워 채택하지 않는다.

→ **(A)로 확정**. 아래 설계는 (A) 기준으로 작성했다.

### 2.2 데이터 파일이 없거나 손상되었을 때 처리

- **파일이 아예 없는 경우(최초 실행)**: 오류가 아니라 빈 목록으로 시작한다. 첫 시료 등록 시 `data/` 폴더와 `samples.json`이 새로 생성된다.
- **파일은 있지만 JSON 형식이 깨진 경우**: → **채택안**: 콘솔에 경고 메시지(`"[경고] samples.json을 읽는 중 문제가 발생해 빈 목록으로 시작합니다."`)를 출력하고 빈 목록으로 계속 진행한다. 단, 이 상태에서 시료를 등록하면 손상되었던 원본 파일이 새 내용으로 덮어써진다는 점을 유의해야 한다 (PoC 범위에서는 백업/복구까지는 다루지 않음).

### 2.3 시료 ID 자동 채번과 영속성의 상호작용

Phase 1에서 `nextSampleNumber`는 항상 1부터 시작했다. 파일에서 기존 데이터를 불러오는 이번 Phase부터는 **재시작 후에도 ID가 중복되지 않아야 한다.**
→ **채택안**: 로드 시 기존 시료들의 ID(`S-001`, `S-002`, …)에서 가장 큰 번호를 찾아 `nextSampleNumber`를 그 다음 값으로 설정한다.

> 위 결정 사항은 모두 확정되었으며, 아래 설계대로 구현을 진행한다.

## 3. 설계 상세

### 3.1 `Util/DataPathResolver` (신규)

```cpp
// Util/DataPathResolver.h
#pragma once
#include <filesystem>

namespace DataPathResolver
{
    // 실행 파일의 현재 작업 디렉터리에서 시작해 상위로 올라가며 *.sln이 있는
    // 폴더(저장소 루트)를 찾고, 그 아래 "data" 디렉터리 경로를 반환한다.
    // 루트를 찾지 못하면 현재 작업 디렉터리 아래 "data"로 대체한다.
    // 디렉터리가 없으면 생성한다.
    std::filesystem::path ResolveDataDirectory();
}
```

```cpp
// Util/DataPathResolver.cpp 구현 스케치
namespace DataPathResolver
{
    namespace fs = std::filesystem;

    namespace
    {
        bool ContainsSolutionFile(const fs::path& dir)
        {
            for (const auto& entry : fs::directory_iterator(dir))
            {
                if (entry.path().extension() == ".sln")
                {
                    return true;
                }
            }
            return false;
        }
    }

    fs::path ResolveDataDirectory()
    {
        fs::path dir = fs::current_path();
        for (int depth = 0; depth < 6; ++depth)
        {
            if (ContainsSolutionFile(dir))
            {
                fs::path dataDir = dir / "data";
                fs::create_directories(dataDir);
                return dataDir;
            }
            if (!dir.has_parent_path() || dir == dir.parent_path())
            {
                break;
            }
            dir = dir.parent_path();
        }

        // 저장소 루트를 못 찾은 경우: 현재 작업 디렉터리 기준으로 대체
        fs::path fallback = fs::current_path() / "data";
        fs::create_directories(fallback);
        return fallback;
    }
}
```

### 3.2 `Util/SampleJsonUtil` (신규)

DataPersistence PoC의 `JsonUtil`과 동일한 방식(외부 라이브러리 없이 고정 스키마만 처리하는 최소 파서/직렬화기)이되, 대상이 struct가 아니라 우리 `Sample` 클래스(getter 기반)라는 점만 다르다.

```cpp
// Util/SampleJsonUtil.h
#pragma once
#include <string>
#include <vector>
#include "../Model/Sample.h"

namespace SampleJsonUtil
{
    std::string Serialize(const std::vector<Sample>& samples);

    // 파싱에 실패하면 예외를 던지지 않고 빈 벡터를 반환한다.
    // (실패 여부는 호출부에서 별도 ok 플래그로 확인)
    std::vector<Sample> Deserialize(const std::string& jsonText, bool& ok);
}
```

**JSON 스키마 (고정)**

```json
[
  {
    "id": "S-001",
    "name": "실리콘 웨이퍼-8인치",
    "avgProductionTimeMin": 0.5,
    "yieldRate": 0.92,
    "stock": 0
  },
  {
    "id": "S-002",
    "name": "GaN 에피택셜-4인치",
    "avgProductionTimeMin": 0.3,
    "yieldRate": 0.78,
    "stock": 0
  }
]
```

- 필드명은 CLAUDE.md에 확정된 통일 규칙(`avgProductionTimeMin`, `yieldRate`, `stock`)을 그대로 사용한다.
- `Serialize`는 각 `Sample`의 getter를 읽어 위 스키마로 문자열을 생성한다. `name`에 포함될 수 있는 `"`, `\`만 최소 이스케이프 처리한다 (DataPersistence PoC와 동일한 범위).
- `Deserialize`는 최소 수준의 손수 파서로, `"key": value` 패턴을 순서에 상관없이 읽어 `Sample`을 구성한다. 배열 구조가 아니거나 필수 키가 없는 등 파싱 실패 시 `ok = false`와 빈 벡터를 반환한다.

### 3.3 `Model/SampleRepository` 변경

```cpp
// SampleRepository.h
#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include "Sample.h"

class SampleRepository
{
public:
    explicit SampleRepository(std::filesystem::path filePath);

    Sample& Add(const std::string& name, double avgProductionTimeMin, double yieldRate);

    const std::vector<Sample>& GetAll() const;
    Sample* FindById(const std::string& id);
    std::vector<const Sample*> FindByNameKeyword(const std::string& keyword) const;

private:
    std::filesystem::path filePath;
    std::vector<Sample> samples;
    int nextSampleNumber = 1;

    std::string GenerateNextId();
    void Load();                                   // 생성자에서 1회 호출
    void Save() const;                             // Add 직후 호출
    void RecoverNextSampleNumberFromLoadedData();   // Load 이후 ID 채번 복구
};
```

- `Add`, `GetAll`, `FindById`, `FindByNameKeyword`는 시그니처가 그대로 유지되므로 `Controller`/`View`는 **수정하지 않는다.**
- 생성자에서 `Load()`를 호출해 파일이 있으면 읽어오고, `Add()` 마지막에 `Save()`를 호출해 즉시 반영한다 (DataPersistence의 "즉시 저장" 전략과 동일).

```cpp
// SampleRepository.cpp 구현 스케치 (핵심 부분만)
SampleRepository::SampleRepository(std::filesystem::path filePath)
    : filePath(std::move(filePath))
{
    Load();
    RecoverNextSampleNumberFromLoadedData();
}

void SampleRepository::Load()
{
    if (!std::filesystem::exists(filePath))
    {
        return; // 최초 실행: 빈 목록으로 시작
    }

    std::ifstream in(filePath);
    std::stringstream buffer;
    buffer << in.rdbuf();

    bool ok = false;
    std::vector<Sample> loaded = SampleJsonUtil::Deserialize(buffer.str(), ok);
    if (!ok)
    {
        std::cout << "[경고] " << filePath.filename().string()
                   << "을(를) 읽는 중 문제가 발생해 빈 목록으로 시작합니다.\n";
        return;
    }
    samples = std::move(loaded);
}

void SampleRepository::Save() const
{
    std::ofstream out(filePath);
    out << SampleJsonUtil::Serialize(samples);
}

Sample& SampleRepository::Add(const std::string& name, double avgProductionTimeMin, double yieldRate)
{
    samples.emplace_back(GenerateNextId(), name, avgProductionTimeMin, yieldRate, 0);
    Save();
    return samples.back();
}
```

`RecoverNextSampleNumberFromLoadedData()`는 로드된 시료들의 ID에서 `S-` 뒤 숫자를 파싱해 최댓값+1을 `nextSampleNumber`에 설정한다 (기존 데이터가 없으면 1 유지).

### 3.4 `main.cpp` 변경

```cpp
#include "Model/SampleRepository.h"
#include "Util/DataPathResolver.h"
#include "View/ConsoleView.h"
#include "Controller/AppController.h"

int main()
{
    auto dataDir = DataPathResolver::ResolveDataDirectory();
    SampleRepository sampleRepository(dataDir / "samples.json");
    ConsoleView view;
    AppController controller(sampleRepository, view);

    controller.Run();

    return 0;
}
```

## 4. 예상 동작 (예시)

```
(최초 실행, data/samples.json 없음)
[1] 시료 관리 → [1] 시료 등록 → 실리콘 웨이퍼-8인치 / 0.5 / 0.92
등록 완료. ID: S-001, 재고: 0
→ <repo root>/data/samples.json 파일이 새로 생성됨

(프로그램 종료 후 재실행)
[1] 시료 관리 → [2] 시료 목록
등록 시료 목록 (총 1종)
ID     이름                평균생산시간   수율    재고
S-001  실리콘 웨이퍼-8인치   0.5           0.92    0

→ [1] 시료 등록 → GaN 에피택셜-4인치 / 0.3 / 0.78
등록 완료. ID: S-002, 재고: 0   ← 재시작 후에도 S-002로 이어서 채번됨 (S-001 재사용 안 됨)
```

## 5. 수동 테스트 체크리스트

- [ ] 빌드 성공 (`.vcxproj`에 `Util/SampleJsonUtil.*`, `Util/DataPathResolver.*` 등록 확인)
- [ ] 최초 실행 시 오류 없이 메인 메뉴가 뜬다 (아직 `data/samples.json`이 없는 상태)
- [ ] 시료 1건 등록 후, 저장소 루트(`.sln`이 있는 폴더)의 `data/samples.json`이 생성되었는지 확인
- [ ] 생성된 `data/samples.json`을 텍스트 에디터로 열어 방금 등록한 시료가 스키마대로(위 4장 예시) 저장되어 있는지 확인
- [ ] 프로그램을 종료 후 재실행 → 시료 목록에 종료 전 등록한 시료가 그대로 남아있는지 확인
- [ ] 재실행 후 새 시료를 추가로 등록 → ID가 이전 최대값 다음 번호로 이어지는지 확인 (예: 기존 `S-002`까지 있었다면 새 시료는 `S-003`)
- [ ] `data/samples.json` 파일 내용을 의도적으로 깨뜨린 뒤(예: 괄호 하나 삭제) 재실행 → 경고 메시지가 뜨고 빈 목록으로 정상 기동하는지 확인 (크래시 없음)
- [ ] Phase 2의 시료 검색 기능이 파일 기반 데이터에 대해서도 동일하게 동작하는지 확인 (회귀 없음)

## 6. 다음 Phase와의 인터페이스 고려사항

- `SampleRepository`의 public 시그니처는 이번 Phase에서도 유지되므로, Phase 4(주문 접수)부터 시작되는 `OrderRepository` 설계 시 동일한 생성자 패턴(`explicit OrderRepository(std::filesystem::path filePath)`)과 `Load`/`Save` 구조를 그대로 재사용할 수 있다.
- `Util/DataPathResolver::ResolveDataDirectory()`는 Order 영속성(Phase 5), 모니터링(Phase 13), 더미 데이터 생성(Phase 14)에서도 동일하게 재사용해 항상 같은 `data/` 폴더를 가리키도록 한다.
