# MobileGlues RenderLab

MobileGlues RenderLab 是一个围绕 MobileGlues 图形兼容层开展实验的代码仓库，重点关注 Android 移动设备上的 OpenGL ES 执行路径，并以 Minecraft Java 版作为重要验证场景。仓库保留 EGL、GLES 兼容、着色器转换和多绘制调用等现有组件，同时用可复现的构建与测试流程评估局部渲染改动。

本仓库的目标是让实验可以被检查、构建和比较，而不是预先承诺某种帧率提升。修改只有在目标设备、目标驱动和实际游戏场景中经过验证，才能形成性能结论。

## 当前状态

当前 Android CI 能够构建 `arm64-v8a` Release AAR，并将产物保存为 GitHub Actions artifact。最近一次成功的 Android CI 对应提交 `e6ba085`。该构建验证了 CI 中的 Android 原生编译和打包流程，但尚未替代真机加载、GPU 驱动正确性检查或 Minecraft 实际场景测试。

仓库中的主要性能实验位于 Compute MultiDraw 的索引重基址处理路径：将一个较大的 draw 拆分为多个索引 tile，再映射到 GLES compute workgroup。实验保留 CPU fallback。该实现仍需要在目标设备验证输出正确性、崩溃稳定性和帧时间表现；当前没有足够的真机数据证明其能提升 Minecraft 整体帧率。

## 设计范围

- 以 OpenGL / OpenGL ES 为目标渲染路径。
- 保持 MobileGlues 现有的 GLES 前端、驱动调用和 EGL 生命周期结构。
- 通过独立实验评估多绘制调度、索引处理、着色器转换及相关 GL 状态路径。
- 使用 Android CI 产出可下载、可追溯到提交的原生库包。
- 以同设备、同场景的帧时间和资源占用数据作为性能判断依据。

本仓库不把一次主机侧检查或一次成功编译当作设备端性能证明，也不声称所有显卡、驱动、游戏版本和模组组合都会得到相同结果。

## 仓库结构

```text
.
├── .github/workflows/
│   ├── build-android.yml       Android arm64-v8a AAR 构建与归档
│   └── build.yml               iOS 动态库构建
├── MobileGlues-cpp/
│   ├── bench/                  MultiDraw 设备内微基准
│   ├── config/                 配置、设备能力和运行状态
│   ├── egl/                    EGL 入口与上下文管理
│   ├── gl/                     OpenGL 前端、状态与功能实现
│   │   ├── FSR1/               FSR1 放大与呈现路径
│   │   ├── glsl/               GLSL 转换和着色器缓存
│   │   └── multidraw.cpp       多绘制实现及 Compute 实验
│   ├── gles/                   GLES 驱动加载与函数表
│   ├── include/                对外接口及兼容头文件
│   ├── shaders/                独立维护的着色器源码
│   ├── tests/                  主机侧逻辑检查
│   ├── 3rdparty/               glslang、SPIRV-Cross 等依赖
│   ├── CMakeLists.txt          原生库构建定义
│   └── build.gradle.kts        Android Library 模块配置
├── build.gradle.kts            Gradle 根工程
├── settings.gradle.kts         Gradle 插件、仓库和模块设置
└── .gitmodules                 Git 子模块清单
```

## 构建环境

Android CI 使用以下环境构建 AAR：

- Ubuntu 24.04 GitHub-hosted runner
- JDK 17
- Gradle 9.5.0
- Android 平台 API 35
- Android NDK 27.3.13750724
- CMake 3.22.1
- 目标 ABI：`arm64-v8a`

首次检出源码时需要初始化子模块：

```sh
git clone --recurse-submodules https://github.com/ylh440104/MobileGlues-RenderLab.git
cd MobileGlues-RenderLab
git submodule update --init --recursive
```

本地构建需要安装与模块配置匹配的 Android SDK、NDK、JDK 和 Gradle。CI 当前使用 Gradle 9.5.0 和 Android Gradle Plugin 9.3.0；Android 模块声明 NDK 25.2.9519653，而 CI 会额外安装 NDK 27.3.13750724。编译时请以模块实际选择的 NDK 和工作流设置为准。构建 Release AAR：

```sh
gradle :MobileGlues-cpp:assembleRelease --no-daemon
```

AAR 预期输出位置：

```text
MobileGlues-cpp/build/outputs/aar/MobileGlues-cpp-release.aar
```

如果只想查看可用 Gradle 任务：

```sh
gradle :MobileGlues-cpp:tasks --all
```

## GitHub Actions 构建

Android 构建工作流位于 `.github/workflows/build-android.yml`，在 `main` 分支发生 push 时运行，也可以通过 GitHub Actions 页面手动触发。成功后会上传名为 `MobileGlues-Android-arm64-v8a-<提交 SHA>` 的 AAR artifact，保留 30 天。工作流会在没有找到 AAR 时失败，避免出现“构建成功但没有产物”的假成功。

最近一次已完成的 Android CI：

- Run：[#47968965237](https://github.com/ylh440104/MobileGlues-RenderLab/actions/runs/47968965237)
- 源码提交：`e6ba0859b128cd830db823ca4cbcd8e897ea1e69`（该提交的 CI 构建成功）
- 产物：`MobileGlues-cpp-release.aar`，包含 `jni/arm64-v8a/libmobileglues.so`
- Release 页面：[android-ci-3fa9248](https://github.com/ylh440104/MobileGlues-RenderLab/releases/tag/android-ci-3fa9248)

Release 页面中的 AAR 是 CI 编译包，便于长期下载；artifact 是对应 Actions run 的临时归档。使用前应确认下载包对应的提交 SHA。

## 主机侧测试

原生逻辑测试脚本位于 `MobileGlues-cpp/tests/run.sh`。在完成子模块初始化后，从项目根目录执行：

```sh
cd MobileGlues-cpp
sh tests/run.sh
```

这些检查用于覆盖可在主机环境验证的纯逻辑，例如像素尺寸计算、帧缓冲附件顺序、uniform 声明和 MultiDraw 重写契约。它们不启动 Android GLES 驱动，不会执行真实 GPU 计算，也不能证明设备驱动上的结果与主机模型一致。

Compute shader 源码可用支持 GLSL ES 3.1 compute shader 的验证器独立检查。例如：

```sh
glslangValidator -S comp MobileGlues-cpp/shaders/multidraw_compute.comp
```

源码中如果维护了嵌入式 shader 字符串，应同时检查嵌入版本与独立 shader 文件是否一致，避免只验证到其中一个副本。

## 性能验证建议

性能比较应至少固定以下条件：设备及系统版本、GPU 驱动、Minecraft 版本、世界与观察位置、渲染距离、窗口分辨率、着色器或模组集合、电源状态、设备温度和测试时长。切换候选实现时不要改变这些条件。

建议记录稳定运行阶段的帧时间百分位数（如 P50、P95、P99）、GPU 与 CPU 占用、温度和是否发生 fallback。短时间峰值 FPS 不能代表稳定体验；若负载或热状态变化明显，应重新测量。

MultiDraw 微基准测的是特定接口和测试负载，不能单独代表完整 Minecraft 帧率。只有游戏场景实测同时显示帧时间改善且画面正确，才能将结果描述为该设备及该场景下的性能提升。

## 已知限制

- Compute MultiDraw 实验可能因 draw 大小和分布不同而出现收益差异；大量小 draw 的表现不能从大 draw 结果推断。
- 主机侧测试不覆盖 GLES 驱动行为、GPU 内存压力、上下文切换或设备热降频。
- Android AAR 成功构建只表示原生代码已编译并打包，不代表已在手机或 Minecraft 中验证。
- 尚无可据以宣称整体帧率提升、固定加速倍数或跨设备普遍收益的真机数据。
- iOS 工作流独立于 Android 工作流；一端构建成功不代表另一端也通过。

## 依赖与许可

项目主体采用 GNU Lesser General Public License v2.1，详情见仓库根目录的 `LICENSE`。第三方依赖保留各自的版权和许可条款；分发时应一并遵守相应依赖的许可要求。
