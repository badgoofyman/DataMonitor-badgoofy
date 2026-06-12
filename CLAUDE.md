# DataMonitor PoC

## 구현 순서

| 순번 | POC | 상태 |
|------|-----|------|
| 1 | ConsoleMVC | 완료 |
| 2 | DataPersistence | 완료 |
| **3** | **DataMonitor** ← 현재 | 🔨 |
| 4 | DummyDataGenerator | 대기 |

### 참고 사항 (ConsoleMVC / DataPersistence)
- **ConsoleMVC**: 폴더 구조, `main.cpp` Debug/Release 분기, UTF-8 with BOM 인코딩 규칙 적용
- **DataPersistence**: JSON 파일 읽기 구조(`IRepository` + nlohmann/json)를 `IReader` 구현에 그대로 활용

---

## 프로젝트 개요

S-Semi 시료 생산주문관리 시스템의 PoC 3단계.  
JSON DB에 저장된 데이터 상태를 콘솔에서 실시간으로 조회하는 관리자 도구.

- **Repository**: `DataMonitor-badgoofy`
- **목적**: 현재 저장된 데이터 상태를 콘솔에서 실시간 조회하는 관리자 도구 구현

---

## 기술 스택

| 항목 | 내용 |
|------|------|
| 언어 | C++20 |
| IDE | Visual Studio 2022 (툴셋 v145) |
| 솔루션 | `DataMonitor.slnx` |
| 프로젝트 | `DataMonitor.vcxproj` |
| 플랫폼 | x64 / Win32, Debug / Release |
| 테스트 | gmock 1.11.0 (NuGet, `packages\gmock.1.11.0`) |
| DB | JSON 파일 (DataPersistence PoC와 동일 포맷) |

---

## 아키텍처

```
DataMonitor/
├── monitor/         # 데이터 읽기 및 콘솔 출력 로직
├── reader/          # JSON 파일 읽기 (IReader 인터페이스 + 구현)
├── test/            # gmock 기반 단위 테스트
└── main.cpp         # 진입점 (모니터링 루프)
```

---

## 구현 범위 (PoC)

- [ ] JSON 파일에서 데이터 읽기 (DataPersistence PoC 구조 참조)
- [ ] 전체 데이터 목록 콘솔 출력
- [ ] 폴링 방식 실시간 갱신 (일정 주기마다 파일 재읽기)
- [ ] 변경 감지 시 화면 갱신 표시
- [ ] gmock 기반 Reader 단위 테스트

---

## 빌드 규칙

- **Debug 빌드 시 단위 테스트 자동 실행**: `main.cpp`의 Debug 조건부 컴파일로 `RUN_ALL_TESTS()` 호출
- **소스 파일 인코딩**: 모든 `.cpp` / `.h` 파일은 **UTF-8 with BOM** (서명 있는 UTF-8) 저장 — 한글 출력 깨짐 방지

```cpp
// main.cpp 구조 예시
int main(int argc, char** argv) {
#ifdef _DEBUG
    ::testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
#else
    // 실제 앱 실행
#endif
}
```

---

## 테스트 가이드

- 테스트 파일은 `test/` 디렉토리에 작성
- gmock 헤더: `#include <gmock/gmock.h>`
- `IReader` 인터페이스를 Mock으로 대체하여 Monitor 로직 격리 테스트
- 파일 없음 / 파싱 오류 / 빈 데이터 등 엣지 케이스 테스트 포함

---

## 코드 작성 원칙

- 파일 읽기는 Reader 레이어에 캡슐화
- Monitor 로직은 Reader 인터페이스에만 의존 (구체 구현에 직접 의존 금지)
- 콘솔 출력 포맷은 가독성 우선 (테이블 형태 권장)
- 폴링 주기는 설정 가능하도록 상수 또는 파라미터로 분리
