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
```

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

## Windows — Visual Studio에서 실행하기

POSIX 의존 코드(SocketCAN)는 Linux에서만 빌드되도록 분리되어 있어서,
OpenCV 예제들은 Windows에서 그대로 컴파일됩니다.

### 1. 준비 (한 번만)

1. **Visual Studio 2022 Community** 설치 시 워크로드에서
   **"C++를 사용한 데스크톱 개발"** 선택 (CMake, Git 포함됨).
2. https://opencv.org/releases/ 에서 **Windows용 패키지**
   (`opencv-4.x.x-windows.exe`)를 받아 실행 → `C:\` 에 압축 해제
   (`C:\opencv` 가 생김. 컴파일된 라이브러리 + 전체 소스 + 예제 포함).
3. 환경 변수 설정 (관리자 아닌 일반 PowerShell에서):

   ```powershell
   setx OPENCV_DIR "C:\opencv\build"
   setx PATH "%PATH%;C:\opencv\build\x64\vc16\bin"   # DLL 경로
   ```

   설정 후 Visual Studio를 (재)시작해야 반영됩니다.

### 2. 프로젝트 열기 & 빌드

1. Visual Studio → **"리포지토리 복제"** 에 저장소 주소 입력
   (또는 이미 받았다면 **파일 → 열기 → 폴더**로 저장소 폴더 열기).
2. `CMakePresets.json` 을 자동 인식합니다. 상단 툴바에서 구성 프리셋
   **"Windows x64 (Visual Studio 2022)"** 선택.
3. **빌드 → 모두 빌드** (Ctrl+Shift+B). `ocv_*` 실행 파일들이 생깁니다.

### 3. 실행

인자가 필요한 예제는 **개발자 PowerShell** (도구 → 명령줄)에서 실행하는 게 간단합니다:

```powershell
mkdir build\output
.\build\Release\ocv_01_basics.exe build\output
.\build\Release\ocv_04_face_detect.exe examples\opencv\data\lena.jpg build\output C:\opencv\build\etc\haarcascades
```

Windows에는 cascade 파일이 `C:\opencv\build\etc\haarcascades` 에 있으므로
04번 예제는 세 번째 인자로 이 경로를 넘겨야 합니다.

VS 안에서 F5 디버깅으로 실행하려면: 솔루션 탐색기에서 실행 파일 우클릭 →
**"디버그 및 시작 설정 추가"** → 생성된 `launch.vs.json` 의 `"args"` 에
위 인자들을 배열로 추가하면 됩니다.

### (선택) CMake 없이 빈 프로젝트에 직접 설정하기

새 "빈 프로젝트"에 예제 .cpp 하나를 넣고 프로젝트 속성에서:

- C/C++ → 추가 포함 디렉터리: `C:\opencv\build\include`
- 링커 → 추가 라이브러리 디렉터리: `C:\opencv\build\x64\vc16\lib`
- 링커 → 입력 → 추가 종속성: `opencv_world4120.lib`
  (Debug 구성은 `opencv_world4120d.lib`, 버전 숫자는 받은 버전에 맞게)
- 구성을 **x64**로 (OpenCV 배포본은 64비트만 제공)

## 참고

- OpenCV 색상 순서는 RGB가 아니라 **BGR**입니다.
- `Mat`의 ROI(`img(Rect)`)는 원본과 메모리를 공유합니다. 독립 복사가 필요하면 `clone()`.
- 카메라 입력은 `cv::VideoCapture cap(0);` 으로 열 수 있습니다 (이 환경엔 카메라 없음).
