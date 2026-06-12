# CLAUDE.md

이 파일은 Claude Code(claude.ai/code)가 이 저장소에서 작업할 때 참고하는 가이드입니다.

## 프로젝트 개요

JSON 파일 입출력을 통한 데이터 저장/불러오기 구조를 구현하는 C++ PoC 프로젝트입니다. CRUD 기능을 포함하며, Visual Studio 2024 / MSBuild 기반 Windows 콘솔 애플리케이션으로 빌드됩니다.

## 빌드 명령어

```powershell
# Debug x64 (개발 기본)
msbuild DataPersistence-KHNam-CRA-3.vcxproj /p:Configuration=Debug /p:Platform=x64

# Release x64
msbuild DataPersistence-KHNam-CRA-3.vcxproj /p:Configuration=Release /p:Platform=x64

# 클린 빌드
msbuild DataPersistence-KHNam-CRA-3.vcxproj /t:Clean /p:Configuration=Debug /p:Platform=x64

# 실행 (빌드 후)
.\x64\Debug\DataPersistence-KHNam-CRA-3.exe
```

## 프로젝트 설정

- **솔루션 파일:** `DataPersistence-KHNam-CRA-3.slnx` (VS 2024 형식)
- **툴셋:** v145 (Visual Studio 2024)
- **C++ 표준:** C++20
- **빌드 구성:** Debug|x64, Release|x64, Debug|Win32, Release|Win32
- **서브시스템:** 콘솔
- **문자 집합:** UTF-8
- **경고 수준:** Level 3, SDL 검사 활성화

## 아키텍처

단일 프로젝트 콘솔 PoC이며, 아래 구조를 기준으로 구현합니다.

```
DataPersistence-KHNam-CRA-3/
├── src/
│   ├── main.cpp            # 진입점, CLI 메뉴 루프
│   ├── Repository.h/.cpp   # JSON 파일 읽기/쓰기 (전체 레코드 로드/저장)
│   └── Model.h             # 데이터 모델 구조체
└── data/
    └── records.json        # 영속 저장 파일
```

### 설계 원칙

- **Repository 패턴:** `Repository` 클래스가 JSON 파일 경로를 소유하고, 애플리케이션 시작 시 전체 문서를 로드하며, Create/Update/Delete 연산 후 디스크에 즉시 플러시합니다.
- **인메모리 저장:** 디스크 연산 사이에는 레코드를 `std::vector` 또는 ID를 키로 하는 `std::unordered_map`으로 메모리에서 관리합니다. JSON 파일은 시작/종료 시점의 단일 진실 공급원입니다.
- **DB 없음:** 영속성은 헤더 전용 JSON 라이브러리(nlohmann/json 권장 ? 단일 헤더 `json.hpp`, 별도 빌드 설정 불필요)를 통한 순수 플랫 JSON으로 구현합니다.

### CRUD 계약

| 연산   | 동작 |
|--------|------|
| Create | 새 ID 부여(자동 증가 또는 UUID), 인메모리 저장소에 추가, 디스크 플러시 |
| Read   | 인메모리 저장소 조회 (시작 이후 디스크 재읽기 없음) |
| Update | ID로 검색, 인메모리 수정, 디스크 플러시 |
| Delete | 인메모리 저장소에서 ID 제거, 디스크 플러시 |

### JSON 라이브러리 설정 (nlohmann/json)

`json.hpp`를 프로젝트 루트 또는 `vendor/` 폴더에 추가한 뒤 include합니다.

```cpp
#include "json.hpp"
using json = nlohmann::json;
```

헤더 전용 방식이므로 NuGet이나 추가 MSBuild 설정이 필요 없습니다.