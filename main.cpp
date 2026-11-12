#include <opencv2/opencv.hpp>
using namespace cv;

int main()
{
    Mat srcMat = imread("D:\\Jinhaijing\\hdu.jpg");
    if (srcMat.empty()) return -1;

    // 提亮原图：每个像素加上 80（OpenCV 自动处理大于 255 的溢出，最多变成纯白）
    Mat dstMat = srcMat + 80;

    imshow("原图", srcMat);
    imshow("提亮后", dstMat);

    waitKey(0);
    return 0;
}