// 06_video.cpp — VideoWriter로 동영상 생성 + 프레임 단위 처리
//
// 공이 튀는 애니메이션 동영상을 만들고(쓰기), 그 동영상을 다시 읽어
// 프레임마다 공을 색상 범위(inRange)로 추적합니다(읽기+처리).
// 카메라가 없는 환경이므로 합성 영상으로 VideoCapture/VideoWriter를
// 연습합니다. 카메라가 있다면 cv::VideoCapture cap(0) 으로 열면 됩니다.
//
// 실행: ./ocv_06_video [출력디렉터리]

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const std::string outDir = argc > 1 ? argv[1] : ".";
    const std::string videoPath = outDir + "/06_bouncing.avi";
    const cv::Size size(640, 480);
    const double fps = 30.0;
    const int numFrames = 90;  // 3초

    // ── 1부: 동영상 쓰기 ─────────────────────────────────────────
    // MJPG 코덱은 별도 라이브러리 없이 대부분의 환경에서 동작
    cv::VideoWriter writer(videoPath,
                           cv::VideoWriter::fourcc('M', 'J', 'P', 'G'),
                           fps, size);
    if (!writer.isOpened()) {
        std::cerr << "VideoWriter 열기 실패" << std::endl;
        return 1;
    }

    cv::Point2f pos(100, 100), vel(7, 5);
    const int radius = 30;
    for (int i = 0; i < numFrames; ++i) {
        pos += vel;  // 벽에 닿으면 반사
        if (pos.x < radius || pos.x > size.width - radius) vel.x = -vel.x;
        if (pos.y < radius || pos.y > size.height - radius) vel.y = -vel.y;

        cv::Mat frame(size, CV_8UC3, cv::Scalar(30, 30, 30));
        cv::circle(frame, pos, radius, cv::Scalar(0, 120, 255), -1);  // 주황 공
        cv::putText(frame, "frame " + std::to_string(i), {10, 30},
                    cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 1);
        writer.write(frame);
    }
    writer.release();
    std::cout << "동영상 저장: " << videoPath << " (" << numFrames
              << "프레임, " << fps << "fps)" << std::endl;

    // ── 2부: 동영상 읽기 + 프레임 처리 (색상 기반 공 추적) ─────────
    cv::VideoCapture cap(videoPath);
    if (!cap.isOpened()) {
        std::cerr << "VideoCapture 열기 실패" << std::endl;
        return 1;
    }

    cv::Mat frame, hsv, mask, traj(size, CV_8UC3, cv::Scalar(0, 0, 0));
    int frameCount = 0, tracked = 0;
    while (cap.read(frame)) {
        ++frameCount;
        // 주황색 범위를 HSV에서 마스킹 → 무게중심이 공의 위치
        cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);
        cv::inRange(hsv, cv::Scalar(5, 150, 150), cv::Scalar(25, 255, 255), mask);
        cv::Moments m = cv::moments(mask, true);
        if (m.m00 > 0) {
            cv::Point c(static_cast<int>(m.m10 / m.m00),
                        static_cast<int>(m.m01 / m.m00));
            cv::circle(traj, c, 3, cv::Scalar(0, 255, 0), -1);
            ++tracked;
        }
    }
    std::cout << "읽은 프레임: " << frameCount << ", 공 추적 성공: "
              << tracked << "프레임" << std::endl;

    const std::string out = outDir + "/06_trajectory.png";
    cv::imwrite(out, traj);
    std::cout << "궤적 이미지 저장: " << out << std::endl;
    return 0;
}
