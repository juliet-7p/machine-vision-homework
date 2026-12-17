# 第三次作业

**学号：24590406** ｜ 环境：Visual Studio 2022 + OpenCV C++

本目录包含 3 道图像处理练习。源代码使用相对路径读取 `images` 中的输入图，并将运行结果保存到 `results`。

---

## 1. Gamma 矫正及查表法 — `main-7.cpp`

**输入图像**：`images/men.png`

**运行效果**：

![Gamma 矫正效果](results/gamma_comparison.png)

**概述**：将输入灰度值归一化到 [0,1]，按 `Output = Input^gamma` 计算并恢复到 [0,255]。分别用逐像素幂运算和 256 项查找表（LUT）实现，取 γ=0.5 提亮暗部、γ=2.0 压暗图像。两个 Gamma 参数下，程序比较了两种算法的结果，输出逐像素一致。

**其他结果**：`results/pixel_*.png` 和 `results/lut_*.png` 分别保存逐像素法和查表法的输出。

---

## 2. 三通道彩色直方图均衡 — `main-8.cpp`

**输入图像**：`images/fruits.jpg`

**运行效果**：

![三通道直方图均衡效果](results/histogram_comparison.png)

**概述**：用 `split()` 将 8 位彩色图像拆分成 B、G、R 三个单通道图像，分别调用 `equalizeHist()` 均衡直方图，再用 `merge()` 合并回彩色图像。结果保存在 `results/equalized.png`。逐通道均衡会改变颜色分布，出现一定色偏。

---

## 3. 暗图 Gamma 矫正与隐藏文字 — `main-9.cpp`

**输入图像**：`images/test3.png`

**运行效果**：

![暗图 Gamma 矫正结果](results/hidden_text_gamma.png)

**文字局部放大**：

![墙面隐藏文字](results/hidden_text_detail.png)

**概述**：为提亮曝光不足图像的暗部，按 `Output = 255 × (Input / 255)^gamma` 建立 256 项查找表，并对 B、G、R 通道应用相同映射。γ=0.25 能拉开暗部灰度差，增强墙面隐藏文字的可见度。程序另截取并放大墙面区域，便于查看细节。

---

### 运行说明

在 Visual Studio 2022 中分别新建或打开配置了 OpenCV 的 C++ 项目，将对应 `main-7.cpp`、`main-8.cpp` 或 `main-9.cpp` 设为入口源文件，并把本目录设为工作目录。运行前确保当前目录结构包含 `images` 和 `results` 文件夹。
