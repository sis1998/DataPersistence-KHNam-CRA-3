# 설계문서: DataPersistence-KHNam-CRA-3

**날짜:** 2026-06-12  
**프로젝트:** C++ JSON 데이터 영속성 PoC  
**환경:** Windows / Visual Studio 2024 / C++20 / MSBuild

---

## 1. 개요 (Overview)

JSON 파일을 단일 영속성 저장소로 사용하는 C++ 콘솔 애플리케이션 PoC.  
사용자는 CLI 메뉴를 통해 레코드에 대한 CRUD(Create · Read · Update · Delete) 작업을 수행하며, 모든 변경은 `data/records.json`에 즉시 반영된다.

**목표:**
- 외부 DB 없이 JSON 파일 하나로 데이터를 영속적으로 유지
- 읽기는 인메모리 캐시에서 처리하여 불필요한 디스크 I/O 최소화
- 단일 헤더 라이브러리(nlohmann/json)만 사용해 빌드 의존성을 최소화

---

## 2. 아키텍처 (Architecture)

```
┌─────────────────────────────────────────────────────┐
│                   main.cpp (CLI 진입점)               │
│  - 메뉴 출력 / 사용자 입력 수신                        │
│  - Repository 인스턴스 보유                            │
│  - CRUD 요청을 Repository에 위임                       │
└──────────────────────┬──────────────────────────────┘
                       │ 호출
┌──────────────────────▼──────────────────────────────┐
│              Repository (.h / .cpp)                   │
│  - 인메모리 저장소: std::unordered_map<int, Record>   │
│  - JSON 파일 경로 보유                                 │
│  - 시작 시 전체 로드 / 변경 시 전체 플러시             │
│  - CRUD 메서드 제공                                    │
└──────────────────────┬──────────────────────────────┘
                       │ 직렬화/역직렬화
┌──────────────────────▼──────────────────────────────┐
│              data/records.json                        │
│  - 레코드 배열 형식: [ { "id":1, "name":"...", ... } ] │
└─────────────────────────────────────────────────────┘
```

**의존성:**
- `json.hpp` (nlohmann/json v3.x) — 프로젝트 루트 또는 `vendor/` 에 단일 파일 배치

---

## 3. 파일 구조 (File Layout)

```
DataPersistence-KHNam-CRA-3/
├── src/
│   ├── main.cpp          # CLI 루프, 메뉴 진입점
│   ├── Repository.h      # Repository 클래스 선언
│   ├── Repository.cpp    # Repository 클래스 구현
│   └── Model.h           # Record 데이터 구조체
├── data/
│   └── records.json      # 런타임 데이터 파일 (앱이 없으면 자동 생성)
├── vendor/
│   └── json.hpp          # nlohmann/json 단일 헤더
└── DataPersistence-KHNam-CRA-3.vcxproj
```

---

## 4. 데이터 모델 (Data Model)

### `Model.h` — `Record` 구조체

| 필드      | 타입          | 설명                        |
|-----------|---------------|----------------------------|
| `id`      | `int`         | 자동 증가 고유 식별자        |
| `name`    | `std::string` | 레코드 이름                  |
| `value`   | `std::string` | 레코드 값 (범용 문자열 필드) |

> PoC 범위에서는 두 개의 문자열 필드로 충분하다. 필드 확장은 `Model.h`와 JSON 직렬화 로직만 수정하면 된다.

**JSON 표현 예시:**
```json
[
  { "id": 1, "name": "Alice", "value": "Engineer" },
  { "id": 2, "name": "Bob",   "value": "Manager"  }
]
```

---

## 5. Repository 설계

### 5.1 인터페이스

```cpp
class Repository {
public:
    explicit Repository(const std::string& filePath);

    // CRUD
    Record      create(const std::string& name, const std::string& value);
    std::vector<Record> readAll() const;
    std::optional<Record> readById(int id) const;
    bool        update(int id, const std::string& name, const std::string& value);
    bool        remove(int id);

private:
    std::string                          filePath_;
    std::unordered_map<int, Record>      store_;
    int                                  nextId_;

    void load();   // 파일 → store_
    void flush();  // store_ → 파일 (전체 덮어쓰기)
};
```

### 5.2 CRUD 동작 명세

| 연산     | 동작                                                                 | 반환값             |
|----------|----------------------------------------------------------------------|--------------------|
| `create` | `nextId_` 채번 → `store_` 삽입 → `flush()`                          | 생성된 `Record`    |
| `readAll`| `store_` 값 전체를 vector로 반환 (디스크 접근 없음)                  | `vector<Record>`   |
| `readById`| `store_.find(id)` → 있으면 반환                                    | `optional<Record>` |
| `update` | `store_.find(id)` → 필드 갱신 → `flush()`                          | 성공 여부 `bool`   |
| `remove` | `store_.erase(id)` → `flush()`                                      | 성공 여부 `bool`   |

### 5.3 ID 채번 전략

- 생성자에서 `load()` 시 `store_`의 최대 ID + 1을 `nextId_`로 초기화
- 파일이 없거나 비어 있으면 `nextId_ = 1`로 시작
- 삭제 후 재사용 없음 (단조 증가)

### 5.4 파일 I/O 전략

- **로드:** 생성자에서 1회만 수행. 파일 없음 → 빈 store로 시작.
- **플러시:** `create` / `update` / `remove` 시 매번 전체 파일 덮어쓰기.  
  PoC 규모에서는 성능 문제가 없으며, 구현 단순성을 우선한다.
- **JSON 포맷:** 들여쓰기 2칸(`json.dump(2)`)으로 사람이 읽기 쉽게 저장.

---

## 6. CLI 메뉴 설계 (main.cpp)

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

- 잘못된 입력은 재입력 요구 (루프 처리)
- 각 작업 후 결과(성공/실패, 생성된 ID 등)를 콘솔에 출력
- `Repository` 인스턴스는 `main()` 스코프에서 한 번 생성, 프로그램 종료 시까지 유지

---

## 7. 오류 처리 (Error Handling)

| 상황                             | 처리 방식                                              |
|----------------------------------|-------------------------------------------------------|
| JSON 파일 없음 (최초 실행)        | 빈 store로 시작, 최초 `flush()` 시 파일 자동 생성      |
| JSON 파싱 실패 (파일 손상)        | `std::cerr`에 오류 출력 후 빈 store로 폴백             |
| 존재하지 않는 ID로 update/delete | `false` 반환 → CLI에서 "존재하지 않는 ID" 메시지 출력  |
| 파일 쓰기 실패                   | `std::runtime_error` throw → main에서 catch 후 출력   |

---

## 8. 빌드 설정 요약

| 항목           | 값                                      |
|----------------|----------------------------------------|
| 컴파일러       | MSVC v145 (Visual Studio 2024)          |
| C++ 표준       | C++20 (`stdcpp20`)                      |
| 기본 구성      | Debug \| x64                            |
| 추가 헤더 경로 | `vendor/` (json.hpp)                    |
| 서브시스템     | Console                                 |
| 경고 수준      | Level3, SDL 검사 활성화                 |

---

## 9. 범위 외 (Out of Scope)

- 멀티스레드 동시 접근 제어 (락, 뮤텍스)
- 네트워크 API / 원격 저장소
- 단위 테스트 프레임워크 (Google Test 등)
- UUID 기반 ID (단조 증가 int로 충분)
- 증분 파일 저장 (항상 전체 플러시)
