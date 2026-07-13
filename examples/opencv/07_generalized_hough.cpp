// 07_generalized_hough.cpp — 일반화 허프 변환(GHT)으로 임의 모양 찾기
//
// 허프 변환은 원래 직선/원처럼 수식으로 표현되는 도형만 검출할 수 있지만,
// Ballard(1981)가 일반화한 GHT는 "템플릿 이미지"로 준 임의의 모양을 장면
// 안에서 찾아냅니다. 원리는 R-table: 템플릿의 기준점에서 각 엣지 픽셀까지의
// 상대 위치를, 엣지의 그래디언트 방향을 키로 저장해 둔 뒤, 장면의 엣지들이
// 기준점 위치에 "투표"하게 하여 누적값이 큰 곳을 검출합니다.
//
// OpenCV에는 두 구현이 있습니다.
//   - GeneralizedHoughBallard : 위치(x, y)만. 회전·크기 고정.
//   - GeneralizedHoughGuil    : 위치 + 회전 + 크기까지. 느리지만 범용.
//
// 카메라나 외부 데이터 없이, 합성 장면을 만들어 검출을 검증합니다.
//
// 실행: ./ocv_07_generalized_hough [출력디렉터리]

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>

// 화살표 모양의 채워진 다각형을 그린다. GHT가 찾을 "임의의 모양".
// 회전/크기에 대칭이 없어서 회전 검출을 눈으로 확인하기 좋다.
static void drawArrow(cv::Mat& img, cv::Point center, double scale,
                      double angleDeg, const cv::Scalar& color) {
    // 원점 기준 화살표 꼭짓점 (오른쪽을 향함)
    const std::vector<cv::Point2f> base = {
        {-40, -12}, {10, -12}, {10, -28}, {45, 0}, {10, 28}, {10, 12}, {-40, 12}};
    const double a = angleDeg * CV_PI / 180.0;
    const double c = std::cos(a), s = std::sin(a);
    std::vector<cv::Point> pts;
    for (const auto& p : base) {
        double x = p.x * scale, y = p.y * scale;
        pts.emplace_back(cv::Point(cvRound(center.x + x * c - y * s),
                                   cvRound(center.y + x * s + y * c)));
    }
    cv::fillConvexPoly(img, pts, color, cv::LINE_AA);
}

int main(int argc, char** argv) {
    const std::string outDir = argc > 1 ? argv[1] : ".";

    // ── 1. 템플릿 만들기 ─────────────────────────────────────────
    // GHT는 회색조 엣지에서 동작한다. 흰 배경에 검은 화살표 하나.
    cv::Mat templ(140, 140, CV_8UC1, cv::Scalar(255));
    drawArrow(templ, {70, 70}, 1.0, 0.0, cv::Scalar(0));

    // ── 2. 장면 만들기 ───────────────────────────────────────────
    // 같은 화살표를 위치·회전·크기를 바꿔가며 배치한다.
    // 첫 번째만 템플릿과 동일(크기 1.0, 0°)하고 나머지는 회전·크기가 다르다.
    // → 회전/크기가 다른 화살표들이 Ballard에게는 "방해물" 역할을 한다.
    cv::Mat scene(600, 800, CV_8UC1, cv::Scalar(255));
    struct Placement { cv::Point pos; double scale, angle; };
    const std::vector<Placement> truth = {
        {{160, 140}, 1.0,   0.0},   // ← 템플릿과 동일 (Ballard가 찾을 것)
        {{540, 150}, 1.3,  40.0},
        {{250, 440}, 0.9, 200.0},
        {{620, 430}, 1.1, 300.0},
    };
    for (const auto& t : truth)
        drawArrow(scene, t.pos, t.scale, t.angle, cv::Scalar(0));

    cv::imwrite(outDir + "/07_template.png", templ);
    cv::imwrite(outDir + "/07_scene.png", scene);
    std::cout << "정답: 화살표 " << truth.size()
              << "개 (1번만 템플릿과 동일, 나머지는 회전·크기 다름)\n";

    cv::Mat vis;
    cv::cvtColor(scene, vis, cv::COLOR_GRAY2BGR);

    // ── 3. Ballard: 위치만 검출 (회전/크기 고정 = 1.0, 0°) ────────
    // 템플릿과 크기·방향이 같은 첫 번째 화살표만 잡힌다.
    {
        auto ballard = cv::createGeneralizedHoughBallard();
        ballard->setTemplate(templ);
        ballard->setMinDist(100);          // 검출 간 최소 거리(px)
        ballard->setLevels(360);           // 그래디언트 방향 양자화 단계
        ballard->setDp(1);                 // 누적기 해상도(1=원본과 동일, 정밀)
        ballard->setVotesThreshold(130);   // 이 표 이상 받은 위치만 검출.
                                           // 높게 잡아 "완전 일치"만 남긴다.

        std::vector<cv::Vec4f> found;      // (x, y, scale, angle)
        ballard->detect(scene, found);
        std::cout << "Ballard(위치 전용) 검출: " << found.size() << "개\n";
        for (const auto& f : found) {
            cv::Point c(cvRound(f[0]), cvRound(f[1]));
            cv::circle(vis, c, 8, cv::Scalar(0, 0, 255), 2);
            cv::putText(vis, "B", {c.x + 10, c.y}, cv::FONT_HERSHEY_SIMPLEX,
                        0.6, cv::Scalar(0, 0, 255), 2);
        }
    }

    // ── 4. Guil: 위치 + 회전 + 크기까지 검출 ─────────────────────
    // 크기·회전이 다른 화살표들도 잡아낸다.
    {
        auto guil = cv::createGeneralizedHoughGuil();
        guil->setTemplate(templ);
        guil->setMinDist(100);
        guil->setLevels(360);
        guil->setDp(2);
        guil->setMaxBufferSize(1000);
        // 크기 탐색 범위 0.7~1.4배
        guil->setMinScale(0.7);
        guil->setMaxScale(1.4);
        guil->setScaleStep(0.05);
        guil->setScaleThresh(40);
        // 회전 탐색 범위 0~360°
        guil->setMinAngle(0);
        guil->setMaxAngle(360);
        guil->setAngleStep(1);
        guil->setAngleThresh(40);
        guil->setPosThresh(40);

        std::vector<cv::Vec4f> found;
        guil->detect(scene, found);
        std::cout << "Guil(위치+회전+크기) 검출: " << found.size() << "개\n";
        for (const auto& f : found) {
            cv::Point c(cvRound(f[0]), cvRound(f[1]));
            double scale = f[2], angle = f[3];
            cv::circle(vis, c, 6, cv::Scalar(0, 160, 0), -1);
            // 검출된 크기·회전으로 화살표를 다시 그려 겹쳐 확인
            drawArrow(vis, c, scale, angle, cv::Scalar(255, 0, 0));
            std::cout << "  위치(" << c.x << "," << c.y << ") 크기 "
                      << cv::format("%.2f", scale) << " 각도 "
                      << cvRound(angle) << "\n";
        }
    }

    const std::string out = outDir + "/07_detections.png";
    cv::imwrite(out, vis);
    std::cout << "저장: " << out
              << " (빨강 원=Ballard, 파랑 화살표=Guil 재구성)\n";
    return 0;
}
