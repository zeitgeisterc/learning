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

## 참고

- OpenCV 색상 순서는 RGB가 아니라 **BGR**입니다.
- `Mat`의 ROI(`img(Rect)`)는 원본과 메모리를 공유합니다. 독립 복사가 필요하면 `clone()`.
- 카메라 입력은 `cv::VideoCapture cap(0);` 으로 열 수 있습니다 (이 환경엔 카메라 없음).
