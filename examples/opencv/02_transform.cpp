// 02_transform.cpp — 이미지 변환: 크기조절, 회전, 자르기, 색공간, 블러, 이진화
//
// 실제 사진(lena.jpg)을 읽어 자주 쓰는 변환들을 적용하고 결과를 저장합니다.
//
// 실행: ./ocv_02_transform <입력이미지> [출력디렉터리]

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
    std::cout << "입력: " << img.cols << "x" << img.rows << std::endl;

    // 1. 크기 조절 (절반으로 축소)
    cv::Mat resized;
    cv::resize(img, resized, {}, 0.5, 0.5, cv::INTER_AREA);

    // 2. 회전 (중심 기준 45도, 크기 유지)
    cv::Mat rot = cv::getRotationMatrix2D(
        cv::Point2f(img.cols / 2.f, img.rows / 2.f), 45, 1.0);
    cv::Mat rotated;
    cv::warpAffine(img, rotated, rot, img.size());

    // 3. 자르기 — Mat의 ROI는 데이터를 공유하므로 clone()으로 복사
    cv::Mat cropped = img(cv::Rect(img.cols / 4, img.rows / 4,
                                   img.cols / 2, img.rows / 2)).clone();

    // 4. 색공간 변환
    cv::Mat gray, hsv;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);

    // 5. 블러 (가우시안)
    cv::Mat blurred;
    cv::GaussianBlur(img, blurred, {15, 15}, 0);

    // 6. 이진화 — Otsu가 임계값을 자동 결정
    cv::Mat binary;
    double otsu = cv::threshold(gray, binary, 0, 255,
                                cv::THRESH_BINARY | cv::THRESH_OTSU);
    std::cout << "Otsu 임계값: " << otsu << std::endl;

    // 7. 히스토그램 평활화 (대비 향상)
    cv::Mat equalized;
    cv::equalizeHist(gray, equalized);

    cv::imwrite(outDir + "/02_resized.png", resized);
    cv::imwrite(outDir + "/02_rotated.png", rotated);
    cv::imwrite(outDir + "/02_cropped.png", cropped);
    cv::imwrite(outDir + "/02_gray.png", gray);
    cv::imwrite(outDir + "/02_blurred.png", blurred);
    cv::imwrite(outDir + "/02_binary.png", binary);
    cv::imwrite(outDir + "/02_equalized.png", equalized);
    std::cout << "저장 완료: " << outDir << "/02_*.png (7개)" << std::endl;
    return 0;
}
