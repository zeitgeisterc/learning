// 04_face_detect.cpp — Haar cascade 얼굴/눈 검출
//
// OpenCV에 포함된 사전학습 Haar cascade 분류기로 얼굴을 찾고,
// 얼굴 영역 안에서 눈을 검출합니다.
//
// 실행: ./ocv_04_face_detect <입력이미지> [출력디렉터리] [cascade디렉터리]
// cascade 기본 경로: /usr/share/opencv4/haarcascades

#include <opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "사용법: " << argv[0]
                  << " <입력이미지> [출력디렉터리] [cascade디렉터리]\n";
        return 1;
    }
    const std::string outDir = argc > 2 ? argv[2] : ".";
    const std::string cascadeDir =
        argc > 3 ? argv[3] : "/usr/share/opencv4/haarcascades";

    cv::Mat img = cv::imread(argv[1]);
    if (img.empty()) {
        std::cerr << "이미지를 열 수 없음: " << argv[1] << std::endl;
        return 1;
    }

    cv::CascadeClassifier faceCascade, eyeCascade;
    if (!faceCascade.load(cascadeDir + "/haarcascade_frontalface_alt.xml") ||
        !eyeCascade.load(cascadeDir + "/haarcascade_eye_tree_eyeglasses.xml")) {
        std::cerr << "cascade 파일 로드 실패: " << cascadeDir << std::endl;
        return 1;
    }

    // 검출은 그레이스케일에서, 대비 보정으로 검출률 향상
    cv::Mat gray;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::equalizeHist(gray, gray);

    std::vector<cv::Rect> faces;
    faceCascade.detectMultiScale(gray, faces, /*scaleFactor=*/1.1,
                                 /*minNeighbors=*/3, 0, /*minSize=*/{60, 60});
    std::cout << "검출된 얼굴: " << faces.size() << "개" << std::endl;

    for (const auto& face : faces) {
        cv::rectangle(img, face, cv::Scalar(0, 255, 0), 2);
        cv::putText(img, "face", {face.x, face.y - 8},
                    cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);

        // 얼굴 영역 내부에서만 눈 검출 (오검출 감소 + 속도 향상)
        std::vector<cv::Rect> eyes;
        eyeCascade.detectMultiScale(gray(face), eyes, 1.1, 3, 0, {20, 20});
        std::cout << "  얼굴 " << face << " 안의 눈: " << eyes.size() << "개\n";
        for (const auto& eye : eyes) {
            cv::Point center(face.x + eye.x + eye.width / 2,
                             face.y + eye.y + eye.height / 2);
            cv::circle(img, center, (eye.width + eye.height) / 4,
                       cv::Scalar(255, 0, 0), 2);
        }
    }

    const std::string out = outDir + "/04_faces.png";
    cv::imwrite(out, img);
    std::cout << "저장: " << out << std::endl;
    return 0;
}
