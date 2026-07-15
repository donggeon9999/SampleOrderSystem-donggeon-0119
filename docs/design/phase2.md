# Phase 2 설계 — 시료 검색

[[../PLAN.md]] Phase 2 범위에 대한 상세 설계. [[phase1.md]]에서 구현한 코드 위에 기능을 얹는다. 리뷰 후 확정되면 이 설계대로 구현을 진행한다.

## 1. 범위 확인

**포함**
- "시료 관리 → 시료 검색" 메뉴 추가 (이름 키워드로 부분 일치 검색)
- `SampleRepository`에 검색 메서드 추가

**제외 (다음 Phase 이후)**
- JSON 파일 영속성 (Phase 3)
- 주문/승인/생산/출고/모니터링

**변경 파일**: 이번 Phase는 신규 파일이 없다. Phase 1에서 만든 기존 파일만 수정한다.
- `Model/SampleRepository.h` / `.cpp`
- `View/ConsoleView.h` / `.cpp`
- `Controller/AppController.h` / `.cpp`

→ `.vcxproj` / `.vcxproj.filters` 변경 불필요 (새 파일 추가 없음).

## 2. 결정이 필요한 사항 (리뷰 요청)

1. **대소문자 구분 여부**
   현재 등록된 시료명은 대부분 한글(대소문자 개념 없음)이지만, PDF 예시처럼 `GaN`, `SiC` 등 영문이 섞인 이름도 있다.
   → **채택안**: 대소문자 구분 없이 부분 일치(substring, case-insensitive) 검색. 사용자가 `gan`을 입력해도 `GaN 에피택셜-4인치`가 검색되도록 한다.
2. **검색 결과가 없을 때 처리**
   → **채택안**: 오류(`ShowError`)가 아니라 "검색 결과가 없습니다."라는 안내 메시지를 보여주고 서브 메뉴로 돌아간다. 검색어와 일치하는 시료가 없는 것은 정상적인 상황이지 잘못된 조작이 아니기 때문이다.
3. **빈 키워드 입력 시 처리**
   → **채택안**: 빈 문자열로 검색하면 전체 시료 목록과 동일한 결과(모든 이름이 빈 문자열을 포함하므로)가 나오도록 별도 예외 처리를 하지 않는다. (별도로 막을 필요가 있다고 판단되면 알려주세요.)

> 특별한 의견이 없으면 위 채택안대로 진행합니다.

## 3. 설계 상세

### 3.1 `SampleRepository` 변경 (Model/SampleRepository.h)

Phase 1에서 유지하기로 한 기존 시그니처(`Add`, `GetAll`, `FindById`)는 그대로 두고, 검색 메서드만 추가한다.

```cpp
class SampleRepository
{
public:
    Sample& Add(const std::string& name, double avgProductionTimeMin, double yieldRate);

    const std::vector<Sample>& GetAll() const;
    Sample* FindById(const std::string& id);

    // 추가: 이름에 keyword가 대소문자 무시하고 포함되는 시료들을 반환 (조회 전용이므로 const 포인터)
    std::vector<const Sample*> FindByNameKeyword(const std::string& keyword) const;

private:
    std::vector<Sample> samples;
    int nextSampleNumber = 1;

    std::string GenerateNextId();
};
```

- 검색은 조회 전용 기능이므로 `FindById`(향후 재고 차감/증가에 쓰일 수 있어 비-const 포인터 유지)와 달리 `const Sample*`를 반환해 "이 결과로는 데이터를 변경하지 않는다"는 의도를 코드로 드러낸다.
- 대소문자 무시 비교는 외부 라이브러리 없이 `std::tolower`를 각 문자에 적용해 소문자로 변환한 뒤 `std::string::find`로 부분 일치를 확인한다.

```cpp
// SampleRepository.cpp 구현 스케치
namespace {
    std::string ToLower(const std::string& text) {
        std::string result = text;
        std::transform(result.begin(), result.end(), result.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return result;
    }
}

std::vector<const Sample*> SampleRepository::FindByNameKeyword(const std::string& keyword) const
{
    std::vector<const Sample*> result;
    std::string lowerKeyword = ToLower(keyword);
    for (const auto& sample : samples)
    {
        if (ToLower(sample.GetName()).find(lowerKeyword) != std::string::npos)
        {
            result.push_back(&sample);
        }
    }
    return result;
}
```

### 3.2 `ConsoleView` 변경

**서브 메뉴 텍스트 갱신**: `[1] 시료 등록  [2] 시료 목록  [3] 시료 검색  [0] 뒤로`

**중복 제거를 위한 리팩터링**: Phase 1의 `ShowSampleList`가 갖고 있던 표 헤더/행 출력 로직을 private 헬퍼로 뽑아, 목록 조회와 검색 결과 출력이 동일한 표 포맷을 공유하도록 한다 (Phase 1에서 지적된 표 정렬 방식은 이번 Phase에서 그대로 유지하고 개선하지 않음 — 별도 이슈로 취급).

```cpp
class ConsoleView
{
public:
    void ShowMainMenu();
    int ReadMenuChoice();

    void ShowSampleMenu();              // 메뉴 텍스트에 [3] 시료 검색 추가
    int ReadSampleMenuChoice();

    std::string PromptSampleName();
    double PromptAvgProductionTimeMin();
    double PromptYieldRate();

    void ShowSampleRegistered(const Sample& sample);
    void ShowSampleList(const std::vector<Sample>& samples);
    void ShowError(const std::string& message);

    // 추가
    std::string PromptSearchKeyword();
    void ShowSampleSearchResults(const std::vector<const Sample*>& results, const std::string& keyword);

private:
    // 추가: 목록/검색 결과가 공유하는 표 출력 헬퍼
    void PrintSampleTableHeader();
    void PrintSampleRow(const Sample& sample);
};
```

- `ShowSampleList`는 내부적으로 `PrintSampleTableHeader()` + 각 원소에 대해 `PrintSampleRow()` 호출로 재구현한다.
- `ShowSampleSearchResults`는 결과가 비어 있으면 `"검색 결과가 없습니다. (검색어: " + keyword + ")"`를 출력하고, 비어 있지 않으면 `"'" + keyword + "' 검색 결과 (총 N건)"` 헤더 후 동일한 `PrintSampleTableHeader/PrintSampleRow`로 출력한다.

### 3.3 `AppController` 변경

```cpp
// AppController.h : private 섹션에 추가
void HandleSearchSample();
```

```cpp
// HandleSampleMenu() 분기 추가
else if (choice == 3)
{
    HandleSearchSample();
}
```

```cpp
// AppController.cpp에 추가
void AppController::HandleSearchSample()
{
    std::string keyword = view.PromptSearchKeyword();
    auto results = sampleRepository.FindByNameKeyword(keyword);
    view.ShowSampleSearchResults(results, keyword);
}
```

## 4. 예상 콘솔 화면 (예시)

```
[시료 관리]
[1] 시료 등록  [2] 시료 목록  [3] 시료 검색  [0] 뒤로
선택 > 3

검색어 > 웨이퍼

'웨이퍼' 검색 결과 (총 1건)
ID     이름                평균생산시간   수율    재고
S-001  실리콘 웨이퍼-8인치   0.5           0.92    0

선택 > 3

검색어 > xyz

검색 결과가 없습니다. (검색어: xyz)
```

## 5. 수동 테스트 체크리스트

- [ ] 빌드: `msbuild ... /p:Configuration=Debug /p:Platform=x64` 성공 (신규 파일 없으므로 vcxproj 변경 없이도 빌드되는지 확인)
- [ ] 시료 관리 서브 메뉴에 `[3] 시료 검색`이 표시된다
- [ ] Phase 1에서 등록한 시료 이름의 일부 문자열로 검색 시 해당 시료가 결과에 나타난다
- [ ] 영문 대소문자를 다르게 입력해도(예: 등록명이 `GaN ...`인데 `gan`으로 검색) 결과가 나온다
- [ ] 존재하지 않는 키워드로 검색 시 "검색 결과가 없습니다" 안내가 나오고 프로그램이 죽지 않는다
- [ ] 검색 후 다시 시료 목록(`[2]`)을 조회했을 때 기존 목록 출력 형식과 동일하게 보인다 (리팩터링으로 인한 회귀 없음 확인)

## 6. 다음 Phase와의 인터페이스 고려사항

- `FindByNameKeyword`는 Phase 3에서 `SampleRepository`가 파일 기반 구현으로 교체될 때도 시그니처를 그대로 유지한다.
- 표 출력 헬퍼(`PrintSampleTableHeader`/`PrintSampleRow`) 분리는 이후 Phase(모니터링 등)에서 유사한 표 포맷이 필요할 때 재사용 여부를 검토할 수 있는 기반이 된다.
