# Be Fools - 개발 환경 정리

Java 경험자 기준으로 C++ 빌드 환경을 설명합니다.

---

## Java vs C++ 빌드 비교

| | Java | C++ |
|---|---|---|
| 소스 파일 | `.java` | `.cpp`, `.h` |
| 컴파일러 | `javac` (JDK에 포함) | `g++` (별도 설치 필요) |
| 실행 파일 | `.class` → JVM이 실행 | `.exe` (직접 실행) |
| 빌드 도구 | Maven, Gradle | CMake |
| 의존성 관리 | Maven Central, Gradle | 패키지 매니저 (MSYS2/pacman) |

Java는 JDK 하나 설치하면 끝이지만, C++은 컴파일러와 빌드 도구를 따로 설치해야 합니다.

---

## 설치한 것들

### 1. MSYS2
**역할**: Windows에서 Linux 계열 개발 도구를 사용할 수 있게 해주는 환경

Java로 치면 "JDK를 받을 수 있는 채널" 같은 역할입니다.
MSYS2 안에 `pacman`이라는 패키지 매니저가 있어서, 이걸로 컴파일러/라이브러리를 설치합니다.

```
설치 위치: C:\msys64\
우리가 쓰는 환경: UCRT64 (C:\msys64\ucrt64\bin\)
```

> **UCRT64를 쓰는 이유**: Windows 최신 런타임(UCRT)과 호환되는 64비트 환경입니다.
> MSYS2 안에 여러 환경(MINGW32, MINGW64, UCRT64 등)이 있는데, 현재 Windows에서는 UCRT64가 표준입니다.

---

### 2. g++ (컴파일러)
**역할**: `.cpp` 소스 파일을 `.exe`로 변환

Java의 `javac`에 해당합니다.

```bash
# MSYS2로 설치한 명령어
pacman -S mingw-w64-ucrt-x86_64-gcc

# 설치 위치
C:\msys64\ucrt64\bin\g++.exe
```

---

### 3. CMake
**역할**: 빌드 과정을 자동화해주는 도구

Java의 Maven/Gradle에 해당합니다.
`CMakeLists.txt`에 프로젝트 구성을 정의하면, CMake가 실제 빌드 명령을 생성해줍니다.

```bash
pacman -S mingw-w64-ucrt-x86_64-cmake
```

**빌드 흐름**:
```
CMakeLists.txt
      ↓  cmake -B build -G "Ninja"   (빌드 설정 생성)
   build/
      ↓  cmake --build build          (실제 컴파일)
BeFools.exe
```

---

### 4. Ninja
**역할**: 실제 빌드를 실행하는 도구 (CMake가 내부적으로 사용)

Maven이 내부적으로 javac를 호출하는 것처럼, CMake가 Ninja를 통해 g++을 호출합니다.
직접 쓸 일은 없고, CMake 설정할 때 `-G "Ninja"`로 지정만 해줍니다.

```bash
pacman -S mingw-w64-ucrt-x86_64-ninja
```

---

### 5. GDB
**역할**: 디버거 (VS Code에서 중단점/변수 확인용)

Java의 IntelliJ 디버거처럼, 코드 실행 중 특정 줄에서 멈추고 변수 값을 확인할 수 있습니다.

```bash
pacman -S mingw-w64-ucrt-x86_64-gdb
```

---

## CMakeLists.txt 읽는 법

```cmake
cmake_minimum_required(VERSION 3.20)          # CMake 최소 버전
project(BeFools VERSION 0.1.0 LANGUAGES CXX)  # 프로젝트 이름

set(CMAKE_CXX_STANDARD 17)                    # C++17 문법 사용 (Java 17 같은 개념)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 컴파일할 소스 파일 목록 (Java의 src 경로 지정과 유사)
set(SOURCES
    src/main.cpp
    src/core/ScoreCalculator.cpp
    src/core/RoundManager.cpp
)

add_executable(BeFools ${SOURCES})            # BeFools.exe 생성
target_include_directories(BeFools PRIVATE src) # #include 탐색 경로
```

> **`.h` 파일은 왜 목록에 없나요?**
> `.h`(헤더 파일)는 직접 컴파일하지 않습니다. `.cpp`가 `#include`로 가져다 씁니다.
> Java로 치면 `interface`를 별도로 javac에 넘기지 않아도 되는 것과 비슷합니다.

---

## `.h`와 `.cpp` 파일 구조

Java는 클래스 하나에 파일 하나(.java)지만, C++은 보통 둘로 나눕니다.

| 파일 | 역할 | Java 비유 |
|---|---|---|
| `.h` (헤더) | 함수/클래스의 **선언** (무엇이 있는지) | `interface` 또는 클래스 시그니처 |
| `.cpp` | 함수/클래스의 **구현** (실제 내용) | 클래스 본문 |

```cpp
// ScoreCalculator.h - 선언만
int GetBaseScore(CardType card, RoundOutcome outcome);

// ScoreCalculator.cpp - 구현
int GetBaseScore(CardType card, RoundOutcome outcome) {
    // 실제 로직
}
```

다른 파일에서 쓸 때는 `.h`만 include합니다:
```cpp
#include "ScoreCalculator.h"  // .cpp는 include하지 않음
```

---

## VS Code 설정 파일

`.vscode/` 폴더 안에 있습니다.

### tasks.json - 빌드 작업 정의
`Ctrl+Shift+B`를 누르면 실행됩니다.
내부적으로 `cmake -B build -G "Ninja"` → `cmake --build build` 순서로 실행합니다.

### launch.json - 실행/디버그 설정
`F5`를 누르면 실행됩니다.
빌드(tasks.json) → `build/BeFools.exe` 실행 → GDB 디버거 연결 순서입니다.

### c_cpp_properties.json - IntelliSense 설정
코드 자동완성, 오류 표시를 위한 설정입니다.
컴파일러 경로와 `#include` 탐색 경로를 알려줍니다.

---

## 자주 쓰는 명령어 (MSYS2 터미널 또는 VS Code 터미널)

```bash
# 패키지 설치
pacman -S 패키지명

# 빌드 설정 초기화 (처음 한 번, 또는 CMakeLists.txt 바꿨을 때)
cmake -B build -G "Ninja"

# 빌드 (소스 코드 수정 후)
cmake --build build

# 실행
./build/BeFools.exe
```

VS Code에서는 `F5` 하나로 빌드+실행이 됩니다.

---

## 앞으로 추가될 것들

| 라이브러리 | 역할 | 설치 방법 |
|---|---|---|
| Raylib | 그래픽 UI | `pacman -S mingw-w64-ucrt-x86_64-raylib` |
| Steamworks SDK | P2P 네트워크, Steam 연동 | Steam 개발자 사이트에서 수동 다운로드 |
