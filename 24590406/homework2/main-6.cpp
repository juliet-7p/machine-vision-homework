// ============================================================
// 书本回正（透视变换）—— OpenCV C++ / Visual Studio 2022
// 功能：自动检测书本封面四角，透视变换为正面矩形
// 输入：book.jpg（放在工程目录下，或修改 imgPath）
// 输出：rectified.jpg
// ============================================================

#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>

using namespace cv;
using namespace std;

// 把 4 个角点按 左上 -> 右上 -> 右下 -> 左下 排序
static vector<Point2f> sortCorners(const vector<Point2f>& in)
{
    vector<Point2f> p = in;
    vector<Point2f> out(4);

    // 用 x+y 区分左上/右下，用 y-x 区分右上/左下
    vector<double> sum(4), dif(4);
    for (int i = 0; i < 4; ++i) {
        sum[i] = p[i].x + p[i].y;
        dif[i] = p[i].y - p[i].x;
    }
    int tl = 0, br = 0, tr = 0, bl = 0;
    for (int i = 1; i < 4; ++i) {
        if (sum[i] < sum[tl]) tl = i;
        if (sum[i] > sum[br]) br = i;
        if (dif[i] < dif[tr]) tr = i;
        if (dif[i] > dif[bl]) bl = i;
    }
    out[0] = p[tl];  // 左上
    out[1] = p[tr];  // 右上
    out[2] = p[br];  // 右下
    out[3] = p[bl];  // 左下
    return out;
}

int main()
{
    // ---------- 0. 参数 ----------
    string imgPath = "book.jpg";   // 待测图片路径
    const double SCALE = 0.5;      // 检测阶段缩放比例（加速，不影响最终画质）
    const int OUT_W = 700;         // 回正后宽度
    const int OUT_H = 1000;        // 回正后高度（约 A5 比例 0.7）

    // ---------- 1. 读图 ----------
    Mat img = imread(imgPath);
    if (img.empty()) {
        cout << "错误：无法读取图片 " << imgPath << endl;
        cout << "请把图片放在工程目录（与 exe 同级），或修改 imgPath。" << endl;
        system("pause");
        return -1;
    }
    cout << "原图尺寸: " << img.cols << " x " << img.rows << endl;

    // ---------- 2. 缩小 + 转 HSV，按蓝色分割封面 ----------
    Mat small;
    resize(img, small, Size(), SCALE, SCALE);

    Mat hsv;
    cvtColor(small, hsv, COLOR_BGR2HSV);

    // 蓝色封面阈值（H: 90~140，S>45，V>40）
    // 若你的书封面是别的颜色，调这里的 HSV 上下限即可
    Mat mask;
    inRange(hsv, Scalar(90, 45, 40), Scalar(140, 255, 255), mask);

    // 形态学：闭运算填补图案空隙，开运算去掉小噪点
    Mat kernel = getStructuringElement(MORPH_RECT, Size(11, 11));
    morphologyEx(mask, mask, MORPH_CLOSE, kernel, Point(-1, -1), 2);
    morphologyEx(mask, mask, MORPH_OPEN, kernel, Point(-1, -1), 2);

    // ---------- 3. 找最大轮廓 -> 凸包 -> 逼近成四边形 ----------
    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        cout << "错误：没有找到任何轮廓，请调整 HSV 阈值。" << endl;
        system("pause");
        return -1;
    }

    int maxIdx = 0;
    double maxArea = 0;
    for (size_t i = 0; i < contours.size(); ++i) {
        double a = contourArea(contours[i]);
        if (a > maxArea) { maxArea = a; maxIdx = (int)i; }
    }

    vector<Point> hull;
    convexHull(contours[maxIdx], hull);   // 凸包：忽略封面图案造成的边缘凹陷

    vector<Point> approx;
    approxPolyDP(hull, approx, 0.02 * arcLength(hull, true), true);

    vector<Point2f> src;
    if (approx.size() == 4) {
        // 还原到原图坐标
        for (auto& pt : approx) {
            src.push_back(Point2f((float)pt.x / (float)SCALE,
                (float)pt.y / (float)SCALE));
        }
        src = sortCorners(src);
        cout << "检测到的四角(TL,TR,BR,BL): ";
        for (auto& p : src) cout << "(" << p.x << "," << p.y << ") ";
        cout << endl;
    }
    else {
        // 兜底：用最小外接矩形取四角
        RotatedRect rect = minAreaRect(contours[maxIdx]);
        Point2f box[4];
        rect.points(box);
        src.assign(box, box + 4);
        src = sortCorners(src);
        for (auto& p : src) { p.x /= (float)SCALE; p.y /= (float)SCALE; }
        cout << "警告：逼近得到 " << approx.size()
            << " 个点，已改用最小外接矩形。" << endl;
    }

    // ---------- 4. 透视变换回正 ----------
    Point2f dst[4] = {
        Point2f(0, 0),
        Point2f((float)OUT_W - 1, 0),
        Point2f((float)OUT_W - 1, (float)OUT_H - 1),
        Point2f(0, (float)OUT_H - 1)
    };
    Mat M = getPerspectiveTransform(src.data(), dst);
    Mat warped;
    warpPerspective(img, warped, M, Size(OUT_W, OUT_H));

    // ---------- 5. 保存 + 显示 ----------
    imwrite("rectified.jpg", warped);
    cout << "已保存: rectified.jpg" << endl;

    imshow("原图", img);
    imshow("回正结果", warped);
    waitKey(0);
    destroyAllWindows();
    return 0;
}