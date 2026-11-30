#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

int main() {
    // 1. 读取图像
    Mat src = imread("D:\\workMV\\holes.jpg");
    if (src.empty()) {
        cout << "错误：无法读取图像，请检查路径！" << endl;
        return -1;
    }

    // 2. 灰度化与高斯模糊
    // 霍夫圆检测对噪点非常敏感，必须先进行强力的高斯模糊
    Mat gray, blurred;
    cvtColor(src, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, blurred, Size(9, 9), 2);

    // 3. 霍夫圆检测 (核心步骤)
    vector<Vec3f> circles;

    HoughCircles(blurred, circles, HOUGH_GRADIENT, 1, 4, 100, 40, 15, 50);

    // 4. 绘制结果并计数
    Mat result = src.clone();
    int count = 0;

    // 遍历检测到的所有圆
    for (size_t i = 0; i < circles.size(); i++) {
        Point center(cvRound(circles[i][0]), cvRound(circles[i][1]));
        int radius = cvRound(circles[i][2]);

    
        // 只保留位于图像右半部分的圆 (排除左侧的巨大圆角)
        if (center.x > src.cols / 3) {
            count++;

            // 绘制圆心 (绿色)
            circle(result, center, 3, Scalar(0, 255, 0), -1);
            // 绘制圆轮廓 (红色)
            circle(result, center, radius, Scalar(0, 0, 255), 2);
            // 绘制外接矩形 (可选，为了展示更清晰)
            rectangle(result, Rect(center.x - radius, center.y - radius, radius * 2, radius * 2), Scalar(255, 0, 0), 1);
        }
    }

    // 5. 输出结果
    cout << "圆孔数量：" << count << endl;
    imwrite("result.jpg", result);

    imshow("src", src);
    imshow("result", result);
    waitKey(0);
    return 0;
}