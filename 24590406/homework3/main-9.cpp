#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <cmath>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    // 1. 从工作目录读取曝光不足的原图。VS 默认以项目目录为工作目录。
    // IMREAD_COLOR 将图片读成 B、G、R 三通道，每个通道的取值为 0~255。
    cv::Mat src = cv::imread("images/test3.png", cv::IMREAD_COLOR);
    // 路径错误或文件损坏时，imread 会返回空矩阵，无法继续进行像素运算。
    if (src.empty()) {
        std::cerr << "Cannot read test3.png\n";
        return 1;
    }

    // 2. 选择 Gamma 指数。课件中的公式为 y = 255 * (x / 255)^gamma。
    // 这里 x 和 y 分别表示某个颜色通道矫正前、后的像素值。
    // 0 < gamma < 1 时提亮，gamma = 1 时保持原值，gamma > 1 时压暗。
    // 本图墙面和文字都很暗，取 0.25 可以拉开暗部相近的像素值。
    // 例如输入 4 和 8 时，输出约为 90 和 107，差值从 4 增加到 17。
    const double gamma = 0.25;

    // 3. 建立 1 行 256 列的查找表。CV_8U 表示无符号 8 位整数。
    // 输入只有 256 种可能，提前计算一次即可，避免为每个像素重复计算幂。
    cv::Mat table(1, 256, CV_8U);
    for (int i = 0; i < 256; ++i) {
        // 用 255.0 做浮点除法，将 i 归一化到 [0, 1]。
        // 如果写成 i / 255，整数除法会让 0~254 的结果全部变成 0。
        double input = i / 255.0;
        // pow 计算归一化后的幂，再乘 255 还原到原来的取值范围。
        // saturate_cast 将结果四舍五入并限制在 [0, 255]，存入第 0 行第 i 列。
        table.at<uchar>(0, i) = cv::saturate_cast<uchar>(255.0 * std::pow(input, gamma));
    }

    // 4. LUT 用每个通道的原始数值作为下标，从同一张表取出矫正值。
    // 例如某个像素的蓝色分量为 4，就用 table 第 4 列的数值 90 替换它。
    // result 保留原图尺寸和三个通道，src 中的原始数据保持不变。
    cv::Mat result;
    cv::LUT(src, table, result);
    if (!cv::imwrite("results/hidden_text_gamma.png", result))
        return 2;

    // 5. 从矫正后的图中截取右侧墙面。坐标原点在左上角，向右为 x，向下为 y。
    // Rect 的四个参数依次是左上角 x、y、区域宽度、区域高度。
    // cols 表示图像宽度，rows 表示高度。这里的比例按 test3.png 的文字位置选取。
    cv::Mat detail;
    cv::Rect wall(src.cols * 2 / 3, src.rows / 3, src.cols / 4, src.rows / 6);
    // result(wall) 选出矩形区域。空 Size 让 OpenCV 根据后面的两个倍数计算尺寸。
    // 水平和垂直方向各放大 3 倍，使用双三次插值估算新增像素的颜色。
    cv::resize(result(wall), detail, cv::Size(), 3, 3, cv::INTER_CUBIC);
    // 局部图单独保存，便于查看文字，完整矫正图 test3_gamma.png 不受影响。
    if (!cv::imwrite("results/hidden_text_detail.png", detail))
        return 3;

    // 6. 在 VS 中直接运行会显示完整图和局部图。命令行传入 --no-gui 时只保存图片。
    // argc 包含程序名，argc == 1 表示没有额外参数，此时不会访问 argv[1]。
    if (argc == 1 || std::string(argv[1]) != "--no-gui") {
        cv::imshow("Gamma = 0.25", result);
        cv::imshow("Detail", detail);
        // 等待用户在图像窗口按键，避免程序执行完毕后窗口立即消失。
        cv::waitKey(0);
    }
    return 0;
}
