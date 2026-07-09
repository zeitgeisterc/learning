// 05_features.cpp — ORB 특징점 검출과 매칭
//
// 원본 이미지와, 원본을 회전+축소한 이미지에서 각각 ORB 특징점을 뽑아
// 서로 매칭합니다. 회전/크기가 달라도 같은 지점이 이어지는 것을 확인할 수
// 있습니다. (파노라마 합성, 물체 추적, SLAM 등의 기반 기술)
//
// 실행: ./ocv_05_features <입력이미지> [출력디렉터리]

#include <opencv2/opencv.hpp>
#include <opencv2/features2d.hpp>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "사용법: " << argv[0] << " <입력이미지> [출력디렉터리]\n";
        return 1;
    }
    const std::string outDir = argc > 2 ? argv[2] : ".";

    cv::Mat img1 = cv::imread(argv[1], cv::IMREAD_GRAYSCALE);
    if (img1.empty()) {
        std::cerr << "이미지를 열 수 없음: " << argv[1] << std::endl;
        return 1;
    }

    // 두 번째 이미지: 원본을 30도 회전 + 0.8배 축소
    cv::Mat rot = cv::getRotationMatrix2D(
        cv::Point2f(img1.cols / 2.f, img1.rows / 2.f), 30, 0.8);
    cv::Mat img2;
    cv::warpAffine(img1, img2, rot, img1.size());

    // 1. ORB 검출기 (SIFT와 달리 특허 문제 없고 빠름)
    auto orb = cv::ORB::create(500);
    std::vector<cv::KeyPoint> kp1, kp2;
    cv::Mat desc1, desc2;
    orb->detectAndCompute(img1, cv::noArray(), kp1, desc1);
    orb->detectAndCompute(img2, cv::noArray(), kp2, desc2);
    std::cout << "특징점: 원본 " << kp1.size() << "개, 변형본 " << kp2.size()
              << "개" << std::endl;

    // 2. 해밍 거리 기반 브루트포스 매칭 (ORB는 이진 기술자)
    cv::BFMatcher matcher(cv::NORM_HAMMING, /*crossCheck=*/true);
    std::vector<cv::DMatch> matches;
    matcher.match(desc1, desc2, matches);

    // 3. 거리순 정렬 후 상위 40개만 사용
    std::sort(matches.begin(), matches.end());
    if (matches.size() > 40) matches.resize(40);
    std::cout << "매칭: " << matches.size() << "개 (상위만 표시)" << std::endl;

    // 4. 결과 그리기
    cv::Mat kpImg, matchImg;
    cv::drawKeypoints(img1, kp1, kpImg, cv::Scalar(0, 255, 0),
                      cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);
    cv::drawMatches(img1, kp1, img2, kp2, matches, matchImg);

    cv::imwrite(outDir + "/05_keypoints.png", kpImg);
    cv::imwrite(outDir + "/05_matches.png", matchImg);
    std::cout << "저장 완료: " << outDir << "/05_*.png (2개)" << std::endl;
    return 0;
}
