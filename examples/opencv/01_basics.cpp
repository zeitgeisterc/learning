// 01_basics.cpp — Mat 기초: 이미지 생성, 도형 그리기, 픽셀 접근, 저장
//
// OpenCV의 핵심 자료구조인 cv::Mat을 만들고, 기본 도형과 텍스트를 그린 뒤
// 파일로 저장합니다. GUI가 없는 환경이므로 imshow 대신 imwrite를 사용합니다.
//
// 실행: ./ocv_01_basics [출력디렉터리]

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const std::string outDir = argc > 1 ? argv[1] : ".";

    // 1. 640x480, 3채널(BGR), 짙은 회색으로 채운 이미지 생성
    cv::Mat img(480, 640, CV_8UC3, cv::Scalar(40, 40, 40));

    // 2. 기본 도형 그리기 (OpenCV 색상은 BGR 순서!)
    cv::line(img, {50, 50}, {590, 50}, cv::Scalar(0, 255, 0), 2);           // 초록 선
    cv::rectangle(img, {50, 90}, {250, 220}, cv::Scalar(255, 0, 0), 3);     // 파란 사각형
    cv::rectangle(img, {280, 90}, {430, 220}, cv::Scalar(0, 0, 255), -1);   // 빨간 채운 사각형
    cv::circle(img, {530, 155}, 60, cv::Scalar(0, 255, 255), 3);            // 노란 원
    cv::ellipse(img, {150, 330}, {90, 50}, 30, 0, 360,
                cv::Scalar(255, 0, 255), 2);                                // 자홍 타원

    // 3. 다각형
    std::vector<cv::Point> pts{{320, 280}, {420, 380}, {320, 380}, {370, 300}};
    cv::polylines(img, pts, /*isClosed=*/true, cv::Scalar(255, 255, 0), 2);

    // 4. 텍스트
    cv::putText(img, "Hello OpenCV " CV_VERSION, {50, 440},
                cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);

    // 5. 픽셀 직접 접근 — 우하단에 100x100 그라디언트 패치
    for (int y = 0; y < 100; ++y)
        for (int x = 0; x < 100; ++x)
            img.at<cv::Vec3b>(370 + y, 530 + x) =
                cv::Vec3b(static_cast<uchar>(x * 255 / 99),
                          static_cast<uchar>(y * 255 / 99), 128);

    // 6. Mat 정보 출력
    std::cout << "이미지 크기: " << img.cols << "x" << img.rows
              << ", 채널: " << img.channels()
              << ", 타입: CV_8UC3" << std::endl;

    const std::string out = outDir + "/01_basics.png";
    cv::imwrite(out, img);
    std::cout << "저장: " << out << std::endl;
    return 0;
}
