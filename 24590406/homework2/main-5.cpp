#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace cv;
using namespace std;

// 将4个角点排序：左上、右上、右下、左下
static void sortCornerPoints(const Point2f in[4], Point2f out[4]) {
    float sumMin = 1e9f, sumMax = -1e9f;
    float diffMin = 1e9f, diffMax = -1e9f;
    for (int i = 0; i < 4; i++) {
        float sumXY = in[i].x + in[i].y;
        float diffYX = in[i].y - in[i].x;
        if (sumXY < sumMin) { sumMin = sumXY; out[0] = in[i]; }
        if (sumXY > sumMax) { sumMax = sumXY; out[2] = in[i]; }
        if (diffYX < diffMin) { diffMin = diffYX; out[1] = in[i]; }
        if (diffYX > diffMax) { diffMax = diffYX; out[3] = in[i]; }
    }
}

int main()
{
    // 读取图片
    string imgName = "lady.jpg";
    Mat srcImg = imread(imgName);
    if (srcImg.empty())
    {
        cout << "图片读取失败，请核对文件名称！" << endl;
        return -1;
    }

    Mat grayImg, binMask;
    cvtColor(srcImg, grayImg, COLOR_BGR2GRAY);
    // 阈值分割，白色背景置黑，图像内容置白
    threshold(grayImg, binMask, 230, 255, THRESH_BINARY_INV);

    // 擦除边缘细边框，防止干扰轮廓提取
    rectangle(binMask, Rect(0, 0, binMask.cols, binMask.rows), Scalar(0), 10);

    // 形态学操作，去除噪点、填充孔洞
    Mat kernelOpen = getStructuringElement(MORPH_RECT, Size(4, 4));
    Mat kernelClose = getStructuringElement(MORPH_RECT, Size(12, 12));
    morphologyEx(binMask, binMask, MORPH_OPEN, kernelOpen);
    morphologyEx(binMask, binMask, MORPH_CLOSE, kernelClose);

    // 轮廓查找，选出面积最大轮廓（倾斜照片区域）
    vector<vector<Point>> contourList;
    findContours(binMask, contourList, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    if (contourList.empty())
    {
        cout << "没有检测到图像主体轮廓！" << endl;
        return -1;
    }

    int maxContourIdx = 0;
    for (size_t i = 1; i < contourList.size(); ++i)
    {
        if (contourArea(contourList[i]) > contourArea(contourList[maxContourIdx]))
        {
            maxContourIdx = static_cast<int>(i);
        }
    }

    RotatedRect rotatedBox = minAreaRect(contourList[maxContourIdx]);
    Point2f fourPts[4], sortedPts[4];
    rotatedBox.points(fourPts);
    sortCornerPoints(fourPts, sortedPts);
    cout << "检测到倾斜角度：" << rotatedBox.angle << " 度" << endl;

    // 计算目标矩形宽高
    float imgW = (float)norm(sortedPts[1] - sortedPts[0]);
    float imgH = (float)norm(sortedPts[3] - sortedPts[0]);
    Point2f targetPts[4] = {
        {0, 0},
        {imgW - 1, 0},
        {imgW - 1, imgH - 1},
        {0, imgH - 1}
    };

    // 透视变换矩阵
    Mat perspectiveMat = getPerspectiveTransform(sortedPts, targetPts);
    Mat warpResult;
    warpPerspective(srcImg, warpResult, perspectiveMat,
        Size(cvRound(imgW), cvRound(imgH)),
        INTER_CUBIC, BORDER_CONSTANT, Scalar(255, 255, 255));
    cout << "矫正完成，输出尺寸：" << warpResult.cols << " × " << warpResult.rows << endl;

    // 保存文件
    imwrite("perspective_correct_out.png", warpResult);
    imwrite("mask_output.png", binMask);
    cout << "✅ 矫正图与掩码图已保存到程序目录！" << endl;

    // 窗口展示
    Mat showSrc, showDst;
    resize(srcImg, showSrc, Size(420, 420));
    resize(warpResult, showDst, Size(420, 420));
    imshow("Source Image", showSrc);
    imshow("Warp Corrected", showDst);
    waitKey(0);
    destroyAllWindows();

    return 0;
}
