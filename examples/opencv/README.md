# OpenCV C++ 예제

OpenCV의 핵심 기능을 하나씩 다뤄보는 실행 가능한 예제 모음입니다.
GUI가 없는 환경에서도 돌 수 있도록 `imshow` 대신 결과를 파일로 저장합니다.

## 설치 및 빌드

```bash
sudo apt install libopencv-dev        # Ubuntu (4.6 기준)
cmake -B build && cmake --build build # OpenCV가 있으면 ocv_* 타겟이 자동 추가됨
```

## 예제 목록

| 실행 파일 | 내용 | 배우는 것 |
|---|---|---|
| `ocv_01_basics` | 이미지 생성, 도형/텍스트 그리기, 픽셀 접근 | `Mat`, `line/rectangle/circle`, `at<Vec3b>` |
| `ocv_02_transform` | 크기조절·회전·자르기·색공간·블러·이진화 | `resize`, `warpAffine`, `cvtColor`, `threshold`(Otsu) |
| `ocv_03_edges_contours` | 엣지 검출과 윤곽선 찾기 | `Canny`, `Sobel`, `findContours`, `boundingRect` |
| `ocv_04_face_detect` | 얼굴·눈 검출 | `CascadeClassifier`, `detectMultiScale` |
| `ocv_05_features` | 특징점 검출·매칭 (회전/축소에도 대응) | `ORB`, `BFMatcher`, `drawMatches` |
| `ocv_06_video` | 동영상 쓰기/읽기 + 색상 기반 물체 추적 | `VideoWriter`, `VideoCapture`, `inRange`, `moments` |
| `ocv_07_generalized_hough` | 일반화 허프 변환(GHT)으로 임의 모양 검출 | `GeneralizedHoughBallard`(위치), `GeneralizedHoughGuil`(위치+회전+크기) |

## 실행

```bash
mkdir -p build/output
IMG=examples/opencv/data/lena.jpg

./build/ocv_01_basics build/output
./build/ocv_02_transform      $IMG build/output
./build/ocv_03_edges_contours $IMG build/output
./build/ocv_04_face_detect    $IMG build/output   # cascade: /usr/share/opencv4/haarcascades
./build/ocv_05_features       $IMG build/output
./build/ocv_06_video build/output
./build/ocv_07_generalized_hough build/output     # 입력 이미지 불필요 (합성 장면 생성)
```

### 07번 — 일반화 허프 변환(GHT)

직선/원만 찾는 기본 허프 변환과 달리, GHT는 **템플릿으로 준 임의의 모양**을
장면에서 찾습니다. 화살표 템플릿 하나로 위치·회전·크기가 제각각인 화살표 4개를
심어둔 합성 장면에서:

- **Ballard** — 위치만 검출(회전·크기 고정). 템플릿과 완전히 같은 1개만 찾음.
- **Guil** — 위치+회전+크기까지 검출. 4개를 모두 찾고 각각의 각도·배율을 복원.

결과 `07_detections.png`에서 파란 화살표(Guil이 복원한 모양)가 원본 위에 겹칩니다.
GHT는 파라미터에 민감합니다 — 작은 모양은 투표 수가 적어 `*Thresh` 값을 낮춰야
잡히고, 너무 낮추면 오검출이 늘어납니다. 코드 주석에 각 파라미터의 역할을 적어뒀습니다.

결과물은 `build/output/`에 PNG(및 06번은 AVI 동영상)로 저장됩니다.
`data/lena.jpg`는 OpenCV 공식 샘플 이미지입니다. 다른 사진을 넣어도 됩니다.

## (선택) OpenCV를 풀소스로 직접 빌드해서 쓰기

apt 패키지(4.6) 대신 최신 소스를 직접 빌드해 링크할 수도 있습니다:

```bash
git clone --depth 1 https://github.com/opencv/opencv.git ~/opencv
cmake -S ~/opencv -B ~/opencv/build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=~/opencv/install \
  -DBUILD_LIST=core,imgproc,imgcodecs,videoio,highgui,objdetect,features2d,calib3d,flann,video,photo \
  -DBUILD_TESTS=OFF -DBUILD_PERF_TESTS=OFF
cmake --build ~/opencv/build -j$(nproc) && cmake --install ~/opencv/build

# 이 프로젝트를 직접 빌드한 OpenCV로 링크
cmake -B build-latest -DOpenCV_DIR=~/opencv/install/lib/cmake/opencv4
cmake --build build-latest -j$(nproc)
LD_LIBRARY_PATH=~/opencv/install/lib ./build-latest/ocv_01_basics .
```

- `BUILD_LIST`로 필요한 모듈만 고르면 4코어 기준 20분 내로 끝납니다
  (전부 빌드하면 1시간+). 이때 일부 모듈이 빠지면 공식 샘플
  (`-DBUILD_EXAMPLES=ON`)은 의존성이 없는 것만 빌드됩니다.
- cascade 파일은 `~/opencv/install/share/opencv4/haarcascades`에 설치되므로
  04번 예제에 세 번째 인자로 넘겨주세요.

## Windows — Visual Studio에서 실행하기 (설치·환경변수 불필요)

POSIX 의존 코드(SocketCAN)는 Linux에서만 빌드되도록 분리되어 있어서,
OpenCV 예제들은 Windows에서 그대로 컴파일됩니다.

기본 Windows 프리셋은 **BUNDLED_OPENCV=ON** 입니다: 빌드할 때 OpenCV
4.13.0 소스를 프로젝트 내부(`build/_deps/opencv-src`)로 자동 다운로드해서
**정적 라이브러리로 함께 빌드**합니다. 시스템에 OpenCV를 설치하거나
환경 변수를 만들 필요가 전혀 없고, 결과 exe는 DLL 없이 단독 실행됩니다.

1. **Visual Studio 2022 Community** 설치 — 워크로드에서
   **"C++를 사용한 데스크톱 개발"** 선택 (CMake, Git 포함됨).
2. Visual Studio → **"리포지토리 복제"** 에 저장소 주소 입력
   (또는 이미 받았다면 **파일 → 열기 → 폴더**).
3. 상단 툴바에서 구성 프리셋
   **"Windows x64 — bundled OpenCV (no install needed)"** 확인 (기본값).
4. **빌드 → 모두 빌드** (Ctrl+Shift+B).
   최초 1회는 OpenCV 전체를 컴파일하므로 20~60분 걸립니다.
   이후에는 캐시되어 예제 코드만 다시 컴파일됩니다.

실행은 **개발자 PowerShell** (도구 → 명령줄)에서:

```powershell
mkdir build\output
.\build\Release\ocv_01_basics.exe build\output
.\build\Release\ocv_04_face_detect.exe examples\opencv\data\lena.jpg build\output build\_deps\opencv-src\data\haarcascades
```

얼굴검출 cascade 파일도 프로젝트 내부(`build\_deps\opencv-src\data\haarcascades`)에
들어오므로 04번 예제엔 이 경로를 세 번째 인자로 넘깁니다.

VS 안에서 F5 디버깅으로 실행하려면: 솔루션 탐색기에서 실행 파일 우클릭 →
**"디버그 및 시작 설정 추가"** → 생성된 `launch.vs.json` 의 `"args"` 에
위 인자들을 배열로 추가하면 됩니다.

> 이미 OpenCV Windows 패키지(`C:\opencv`)를 설치했고 그걸 쓰고 싶다면
> `OPENCV_DIR` 환경 변수를 `C:\opencv\build` 로 설정한 뒤
> **"Windows x64 — preinstalled OpenCV"** 프리셋을 선택하면 됩니다.
> 첫 빌드가 훨씬 빠른 대신 실행 시 OpenCV DLL 경로가 PATH에 있어야 합니다.

Linux/macOS에서도 같은 무설치 방식을 쓸 수 있습니다:

```bash
cmake --preset bundled && cmake --build --preset bundled -j$(nproc)
```

## 참고

- OpenCV 색상 순서는 RGB가 아니라 **BGR**입니다.
- `Mat`의 ROI(`img(Rect)`)는 원본과 메모리를 공유합니다. 독립 복사가 필요하면 `clone()`.
- 카메라 입력은 `cv::VideoCapture cap(0);` 으로 열 수 있습니다 (이 환경엔 카메라 없음).
