#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>

using namespace cv;
using namespace std;

int main() {
    // 1. 读取
    Mat src = imread("D:\\workMV\\coins.jpg");
    if (src.empty()) {
        cout << "无法读取图像，请检查路径！" << endl;
        return -1;
    }

    // 2. 灰度化
    Mat gray;
    cvtColor(src, gray, COLOR_BGR2GRAY);

    // 3. 高斯模糊 (去除噪点，为自适应阈值做准备)
    Mat blurred;
    GaussianBlur(gray, blurred, Size(7, 7), 2);

    // 4. 自适应阈值二值化 (核心修改：替代 Otsu，解决反光和阴影)
    Mat binary;
    // 参数说明：blockSize=51 (邻域大小，必须是奇数), C=10 (微调常数)
    // 如果你的硬币很大或很小，可以调整 51 这个数值 (如 31, 71, 91)
    adaptiveThreshold(blurred, binary, 255, ADAPTIVE_THRESH_MEAN_C, THRESH_BINARY, 51, 10);

    // 5. 形态学开运算 (去除背景上的细小反光白点)
    Mat kernel_open = getStructuringElement(MORPH_ELLIPSE, Size(3, 3));
    morphologyEx(binary, binary, MORPH_OPEN, kernel_open);

    // 6. 形态学闭运算 (填补硬币内部的残余小黑洞)
    Mat kernel_close = getStructuringElement(MORPH_ELLIPSE, Size(7, 7));
    Mat morph;
    morphologyEx(binary, morph, MORPH_CLOSE, kernel_close, Point(-1, -1), 1);

    // 7. 连通域分析
    Mat labels, stats, centroids;
    int num_components = connectedComponentsWithStats(morph, labels, stats, centroids, 8, CV_32S);

    // 8. 统计硬币数量并绘制
    int coin_count = 0;
    Mat result = src.clone();

    // 遍历所有连通域 (从1开始，0是背景)
    for (int i = 1; i < num_components; i++) {
        int area = stats.at<int>(i, CC_STAT_AREA);
        int left = stats.at<int>(i, CC_STAT_LEFT);
        int top = stats.at<int>(i, CC_STAT_TOP);
        int width = stats.at<int>(i, CC_STAT_WIDTH);
        int height = stats.at<int>(i, CC_STAT_HEIGHT);

        // --- 过滤条件 1：边缘过滤 ---
        // 排除紧贴图像边缘的连通域（解决四周白边和半截硬币的问题）
        int margin = 10;
        if (left <= margin || top <= margin ||
            left + width >= src.cols - margin ||
            top + height >= src.rows - margin) {
            continue;
        }

        // --- 过滤条件 2：面积过滤 ---
        // 排除太小的噪点和太大的背景块
        if (area > 1500 && area < 30000) {

            // --- 过滤条件 3：形状过滤 (可选，进一步确保是圆形) ---
            float aspect_ratio = (float)width / height;
            if (aspect_ratio < 0.6 || aspect_ratio > 1.4) {
                continue; // 长宽比太离谱的不要（比如细长条）
            }

            coin_count++;

            // 绘制红框
            rectangle(result, Rect(left, top, width, height), Scalar(0, 0, 255), 2);

            // 绘制中心绿点
            Point center(centroids.at<double>(i, 0), centroids.at<double>(i, 1));
            circle(result, center, 3, Scalar(0, 255, 0), -1);

            // 标注序号
            putText(result, to_string(coin_count), Point(left, top - 8),
                FONT_HERSHEY_SIMPLEX, 0.7, Scalar(255, 0, 0), 2);
        }
    }

    // 9. 输出结果
    cout << "=============================" << endl;
    cout << "检测到的硬币数量: " << coin_count << endl;
    cout << "=============================" << endl;

    // 10. 显示图像
    imshow("1. Original", src);
    imshow("2. Binary", binary); // 检查自适应阈值效果
    imshow("3. Morph", morph);   // 检查形态学处理效果
    imshow("4. Result", result);
    imwrite("Result.jpg", result);
    waitKey(0);
    return 0;
}