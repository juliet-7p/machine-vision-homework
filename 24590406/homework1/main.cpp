#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

int main() {
    // 1. 读取图像
    // 请将 "paperclips.jpg" 替换为你实际的图片路径
    Mat src = imread("D:\\workMV\\paperclips.jpg");
    if (src.empty()) {
        cout << "无法读取图像，请检查路径！" << endl;
        return -1;
    }

    // 裁剪边缘 10 像素 (根据黑边宽度调整)
    int border = 10;
    Rect roi(border, border, src.cols - 2 * border, src.rows - 2 * border);
    Mat src_roi = src(roi);

    // 后续所有操作使用 src_roi 代替 src
    Mat gray;
    cvtColor(src_roi, gray, COLOR_BGR2GRAY);
    // ... 后续代码保持不变，最后在 src_roi 上绘制结果

    // 3. 高斯模糊 (去除背景噪点)
    GaussianBlur(gray, gray, Size(5, 5), 0);

    // 4. 二值化 (Otsu阈值 + 反转)
    // THRESH_BINARY_INV 使得黑色回形针变成白色(255)，白色背景变成黑色(0)
    Mat binary;
    threshold(gray, binary, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);

    // 5. 形态学操作 (关键步骤)
    // 回形针中间有缝隙，闭运算可以填充这些缝隙，使一个回形针连成一个整体
    Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
    Mat morph;
    morphologyEx(binary, morph, MORPH_CLOSE, kernel, Point(-1, -1), 2); // 迭代2次

    // 6. 连通域分析
    Mat labels, stats, centroids;
    int num_components = connectedComponentsWithStats(morph, labels, stats, centroids, 8, CV_32S);

    // 7. 统计回形针数量
    int paperclip_count = 0;
    Mat result = src.clone(); // 用于绘制结果

    // 遍历所有连通域 (从1开始，因为0是背景)
    for (int i = 1; i < num_components; i++) {
        int area = stats.at<int>(i, CC_STAT_AREA);

        // 面积过滤：排除太小的噪点 (例如面积小于200的)
        // 这里的阈值需要根据你的实际图片分辨率微调
        if (area > 200 && area < 50000) {
            paperclip_count++;

            // 获取边界框并绘制
            int left = stats.at<int>(i, CC_STAT_LEFT);
            int top = stats.at<int>(i, CC_STAT_TOP);
            int width = stats.at<int>(i, CC_STAT_WIDTH);
            int height = stats.at<int>(i, CC_STAT_HEIGHT);

            // 绘制红色矩形框
            rectangle(result, Rect(left, top, width, height), Scalar(0, 0, 255), 2);

            // 绘制中心点
            Point center(centroids.at<double>(i, 0), centroids.at<double>(i, 1));
            circle(result, center, 3, Scalar(0, 255, 0), -1);

            // 标注序号
            putText(result, to_string(paperclip_count), Point(left, top - 5),
                FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 0, 0), 2);
        }
    }

    // 8. 输出结果
    cout << "检测到的回形针数量: " << paperclip_count << endl;

    // 显示图像
    imshow("Original", src);
    imshow("Binary", binary);
    imshow("Morphology (Filled)", morph); // 检查闭运算后的效果，确保每个回形针是一个白块
    imshow("Result", result);

    imwrite("result.jpg", result);

    waitKey(0);
    return 0;
}