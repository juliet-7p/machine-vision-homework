#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <string>
#include <vector>

// 练习二：对 8 位彩色图像的 B、G、R 三个通道分别做直方图均衡。
cv::Mat equalizeBGR(const cv::Mat& src)
{
    CV_Assert(!src.empty() && src.type() == CV_8UC3);
    std::vector<cv::Mat> channels;
    cv::split(src, channels);

    // 拆分后每个通道都是 8 位单通道图像，可以直接调用 equalizeHist。
    for (cv::Mat& channel : channels)
        cv::equalizeHist(channel, channel);

    cv::Mat dst;
    cv::merge(channels, dst);
    return dst;
}

cv::Mat panel(const cv::Mat& image, const std::string& title)
{
    cv::Mat result;
    cv::copyMakeBorder(image, result, 40, 4, 4, 4, cv::BORDER_CONSTANT, cv::Scalar::all(32));
    cv::putText(result, title, {14, 27}, cv::FONT_HERSHEY_SIMPLEX, 0.62, cv::Scalar::all(255), 1, cv::LINE_AA);
    return result;
}

int main(int argc, char* argv[])
{
    cv::Mat color = cv::imread("images/fruits.jpg", cv::IMREAD_COLOR);
    if (color.empty()) {
        std::cerr << "Cannot read fruits.jpg\n";
        return 1;
    }
    cv::Mat equalized = equalizeBGR(color);
    CV_Assert(equalized.size() == color.size() && equalized.type() == color.type());
    std::cout << "Equalized: " << equalized.size() << ", channels = " << equalized.channels() << '\n';
    cv::Mat comparison;
    cv::hconcat(panel(color, "Original"), panel(equalized, "Equalized (BGR)"), comparison);
    if (!cv::imwrite("results/equalized.png", equalized) ||
        !cv::imwrite("results/histogram_comparison.png", comparison))
        return 2;

    if (argc == 1 || std::string(argv[1]) != "--no-gui") {
        cv::imshow("Histogram Equalization", comparison);
        cv::waitKey(0);
    }
    return 0;
}
