#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

// 归一化到 [0,1]，做幂运算，再恢复到 [0,255] 并四舍五入。
uchar correctGray(int value, double gamma)
{
    double input = value / 255.0;
    double output = std::pow(input, gamma);
    return cv::saturate_cast<uchar>(output * 255.0);
}

// 方法一：每个像素都进行一次幂运算。
cv::Mat gammaByPixel(const cv::Mat& src, double gamma)
{
    cv::Mat dst(src.size(), CV_8UC1);
    for (int y = 0; y < src.rows; ++y)
        for (int x = 0; x < src.cols; ++x)
            dst.at<uchar>(y, x) = correctGray(src.at<uchar>(y, x), gamma);
    return dst;
}

// 方法二：预先计算 256 个灰度值的映射，再用原灰度值查表。
cv::Mat gammaByLUT(const cv::Mat& src, double gamma)
{
    uchar lut[256];
    for (int i = 0; i < 256; ++i)
        lut[i] = correctGray(i, gamma);

    cv::Mat dst(src.size(), CV_8UC1);
    for (int y = 0; y < src.rows; ++y)
        for (int x = 0; x < src.cols; ++x)
            dst.at<uchar>(y, x) = lut[src.at<uchar>(y, x)];
    return dst;
}

cv::Mat panel(const cv::Mat& image, const std::string& title)
{
    cv::Mat result;
    cv::copyMakeBorder(image, result, 40, 4, 4, 4, cv::BORDER_CONSTANT | cv::BORDER_ISOLATED, cv::Scalar::all(32));
    cv::putText(result, title, {14, 27}, cv::FONT_HERSHEY_SIMPLEX, 0.62, cv::Scalar::all(255), 1, cv::LINE_AA);
    return result;
}

int main(int argc, char* argv[])
{
    cv::Mat image = cv::imread("images/men.png", cv::IMREAD_GRAYSCALE);
    if (image.empty()) {
        std::cerr << "Cannot read men.png\n";
        return 1;
    }

    // 本题的 men.png 是三联图，截取左侧原图，去掉分隔线。
    cv::Mat src = image;
    if (image.cols == 977 && image.rows == 361)
        src = image(cv::Rect(5, 2, 315, 358));

    std::vector<cv::Mat> panels{panel(src, "Original")};
    for (double gamma : {0.5, 2.0}) {
        cv::Mat direct = gammaByPixel(src, gamma);
        cv::Mat lookup = gammaByLUT(src, gamma);
        int different = cv::countNonZero(direct != lookup);
        std::cout << "gamma = " << gamma << ", different pixels = " << different << '\n';
        if (different != 0)
            return 2;

        std::string value = cv::format("%.1f", gamma);
        if (!cv::imwrite("results/pixel_" + value + ".png", direct) ||
            !cv::imwrite("results/lut_" + value + ".png", lookup))
            return 3;
        panels.push_back(panel(direct, "Gamma = " + value));
    }

    cv::Mat comparison;
    cv::hconcat(panels, comparison);
    if (!cv::imwrite("results/gamma_comparison.png", comparison))
        return 3;

    if (argc == 1 || std::string(argv[1]) != "--no-gui") {
        cv::imshow("Gamma Correction", comparison);
        cv::waitKey(0);
    }
    return 0;
}
