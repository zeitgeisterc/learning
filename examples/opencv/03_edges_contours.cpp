// 03_edges_contours.cpp — Canny 엣지 검출과 윤곽선(contour) 검출
//
// 엣지 검출 후 윤곽선을 찾아 면적이 큰 것들만 원본 위에 색깔별로 그립니다.
//
// 실행: ./ocv_03_edges_contours <입력이미지> [출력디렉터리]

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "사용법: " << argv[0] << " <입력이미지> [출력디렉터리]\n";
        return 1;
    }
    const std::string outDir = argc > 2 ? argv[2] : ".";

    cv::Mat img = cv::imread(argv[1]);
    if (img.empty()) {
        std::cerr << "이미지를 열 수 없음: " << argv[1] << std::endl;
        return 1;
    }

    // 1. 전처리: 그레이스케일 + 노이즈 제거용 블러
    cv::Mat gray, blurred;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, {5, 5}, 0);

    // 2. Canny 엣지 검출 (하한:상한 = 1:2 ~ 1:3 권장)
    cv::Mat edges;
    cv::Canny(blurred, edges, 60, 180);

    // 3. 소벨(Sobel) 그래디언트 — Canny 내부에서 쓰는 원리 확인용
    cv::Mat gx, gy, sobel;
    cv::Sobel(blurred, gx, CV_16S, 1, 0);
    cv::Sobel(blurred, gy, CV_16S, 0, 1);
    cv::convertScaleAbs(gx, gx);
    cv::convertScaleAbs(gy, gy);
    cv::addWeighted(gx, 0.5, gy, 0.5, 0, sobel);

    // 4. 윤곽선 검출
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    std::cout << "윤곽선 개수: " << contours.size() << std::endl;

    // 5. 면적 100px 이상만 무작위 색으로 그리고 외접 사각형 표시
    cv::Mat contourImg = img.clone();
    cv::RNG rng(12345);
    int drawn = 0;
    for (const auto& c : contours) {
        if (cv::contourArea(c) < 100) continue;
        cv::Scalar color(rng.uniform(0, 256), rng.uniform(0, 256), rng.uniform(0, 256));
        cv::drawContours(contourImg, std::vector<std::vector<cv::Point>>{c},
                         -1, color, 2);
        cv::rectangle(contourImg, cv::boundingRect(c), color, 1);
        ++drawn;
    }
    std::cout << "면적 100px 이상 윤곽선: " << drawn << "개" << std::endl;

    cv::imwrite(outDir + "/03_canny.png", edges);
    cv::imwrite(outDir + "/03_sobel.png", sobel);
    cv::imwrite(outDir + "/03_contours.png", contourImg);
    std::cout << "저장 완료: " << outDir << "/03_*.png (3개)" << std::endl;
    return 0;
}
