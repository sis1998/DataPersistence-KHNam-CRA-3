# DataPersistence-KHNam-CRA-3

JSON 파일을 단일 저장소로 사용하는 C++ CRUD 콘솔 애플리케이션 PoC.

## 요구 환경

| 항목 | 버전 |
|------|------|
| Visual Studio | 2024 (v145) |
| C++ 표준 | C++20 |
| OS | Windows 10/11 x64 |

## 빌드

```powershell
# Debug x64 (기본)
msbuild DataPersistence-KHNam-CRA-3.vcxproj /p:Configuration=Debug /p:Platform=x64

# Release x64
msbuild DataPersistence-KHNam-CRA-3.vcxproj /p:Configuration=Release /p:Platform=x64

# 클린 빌드
msbuild DataPersistence-KHNam-CRA-3.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=x64
```

> Visual Studio에서 여는 경우 `DataPersistence-KHNam-CRA-3.slnx`를 사용합니다.

## 실행

```powershell
# 프로젝트 루트에서 실행 (data/records.json 경로 기준)
.\x64\Debug\DataPersistence-KHNam-CRA-3.exe
```

```
===== 데이터 관리 시스템 =====
1. 전체 조회
2. ID로 조회
3. 레코드 추가
4. 레코드 수정
5. 레코드 삭제
0. 종료
선택: _
```

## 프로젝트 구조

```
DataPersistence-KHNam-CRA-3/
├── src/
│   ├── main.cpp          # CLI 메뉴 루프
│   ├── Repository.h/.cpp # CRUD 로직 + JSON 파일 I/O
│   └── Model.h           # Record 구조체 (id, name, value)
├── data/
│   └── records.json      # 영속 데이터 파일 (없으면 자동 생성)
├── vendor/
│   └── json.hpp          # nlohmann/json v3.11.3 (단일 헤더)
└── docs/
    └── superpowers/specs/
        └── 2026-06-12-data-persistence-design.md
```

## 입출력 파일

### 입력 — `data/records.json`

애플리케이션 시작 시 읽어 들이는 영속 데이터 파일입니다.

- **위치**: 실행 파일 기준 `data/records.json` (프로젝트 루트 기준 상대 경로)
- **형식**: UTF-8 JSON 배열
- **파일 없음**: 존재하지 않으면 빈 저장소로 시작하며, 최초 Create 시 자동 생성됩니다.
- **파일 손상**: JSON 파싱에 실패하면 오류를 출력하고 빈 저장소로 폴백합니다.

```json
[
  { "id": 1, "name": "홍길동", "value": "Engineer" },
  { "id": 2, "name": "김철수", "value": "Manager" }
]
```

| 필드    | 타입   | 설명                        |
|---------|--------|-----------------------------|
| `id`    | number | 자동 증가 고유 식별자 (1부터 시작, 재사용 없음) |
| `name`  | string | 레코드 이름                  |
| `value` | string | 레코드 값                    |

### 출력 — `data/records.json`

Create / Update / Delete 연산이 완료될 때마다 전체 파일을 덮어씁니다.

- **인코딩**: UTF-8
- **들여쓰기**: 2칸 (사람이 읽기 쉬운 포맷)
- **정렬**: `unordered_map` 특성상 ID 순서가 보장되지 않습니다. 순서에 의존하는 외부 처리가 필요하다면 `id` 기준으로 정렬 후 사용하세요.

## 아키텍처 개요

- **Repository**: 시작 시 JSON 파일을 `unordered_map<int, Record>`으로 전체 로드. 읽기는 메모리에서, 쓰기(Create/Update/Delete)는 매번 파일 전체 플러시.
- **ID 채번**: 자동 증가 int (최대 ID + 1, 재사용 없음).
- **의존성**: `vendor/json.hpp` 단일 헤더만 사용 — NuGet/CMake 불필요.
