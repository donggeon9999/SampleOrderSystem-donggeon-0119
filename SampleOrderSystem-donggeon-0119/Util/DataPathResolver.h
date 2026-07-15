#pragma once
#include <filesystem>

// 실행 파일의 작업 디렉터리에서 시작해 상위로 올라가며 저장소 루트(.sln이 있는 폴더)를
// 찾고, 그 아래 "data" 디렉터리 경로를 반환한다. 루트를 찾지 못하면 현재 작업
// 디렉터리 아래 "data"로 대체한다. 반환하는 디렉터리는 항상 생성되어 있음을 보장한다.
namespace DataPathResolver
{
    std::filesystem::path ResolveDataDirectory();
}
