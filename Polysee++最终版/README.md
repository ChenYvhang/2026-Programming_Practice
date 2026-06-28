# PolyMemoryViz — C++ 多态与内存可视化工具

一个基于 Qt/C++ 的交互式教学工具，用于可视化 C++ 多态机制、虚函数分派、对象内存布局，并集成 DeepSeek AI 助手实现智能教学问答。

---

## 目录

- [功能特性](#功能特性)
- [环境要求](#环境要求)
- [快速开始](#快速开始)
  - [通过 Qt Creator 打开与编译](#通过-qt-creator-打开与编译)
  - [通过命令行编译](#通过-命令行编译)
- [配置 API Key](#配置-api-key)
- [使用说明](#使用说明)
- [项目结构](#项目结构)
- [常见问题](#常见问题)

---

## 功能特性

- **C++ 代码解析**：输入任意 C++ 代码，自动提取类层次、对象实例、虚表布局和成员变量
- **三种多态视图**：继承树（Inheritance Tree）、静态绑定（Static Binding）、动态绑定（Dynamic Binding）
- **内存布局可视化**：栈内存 / 堆内存双列展示，详细显示 vptr、成员偏移、padding 对齐
- **逐步执行轨迹**：时间线滑块驱动，逐行展示对象创建、多态调用、内存释放的全过程
- **PolySee AI 助手**：接入 DeepSeek 大语言模型，右键点击任意内存块即可呼叫 AI 解释
- **What-If 沙盘**：生成代码变体的"平行时空"内存快照，不修改原始代码
- **排雷模拟**：自动检测对象切片、缺少虚析构函数、悬空指针、菱形继承等常见陷阱
- **深色 / 浅色主题**：一键切换，适配不同使用环境
- **图片导出**：支持将可视化视图导出为 PNG 图片

---

## 环境要求

| 依赖 | 版本要求 | 说明 |
|------|---------|------|
| **Qt** | 5.15+ 或 6.x | 需要 Widgets 和 Network 模块 |
| **C++ 编译器** | 支持 C++17 | MSVC 2019+、GCC 8+、Clang 10+ |
| **CMake** | 3.16+ | 构建系统 |
| **操作系统** | Windows / Linux / macOS | 跨平台支持 |

---

## 快速开始

### 通过 Qt Creator 打开与编译

**第一步：安装 Qt 和 Qt Creator**

1. 访问 [Qt 官方下载页面](https://www.qt.io/download-qt-installer) 下载 Qt Online Installer
2. 运行安装程序，在选择组件时确保勾选：
   - **Qt 版本**：推荐 Qt 6.5+ 或 Qt 5.15.x
   - **模块**：`MSVC 2019 64-bit`（Windows）或对应的桌面编译套件
   - **Qt Creator**：最新版本
   - **CMake**：如果安装程序中未包含，可从 [cmake.org](https://cmake.org/download/) 单独安装
3. 完成安装后启动 Qt Creator

**第二步：打开项目**

1. 启动 **Qt Creator**
2. 点击菜单栏 **文件（File）→ 打开文件或项目（Open File or Project...）**
3. 浏览到项目根目录 `v2.3.2`，选择 **`CMakeLists.txt`** 文件
4. 点击 **打开（Open）**

**第三步：配置编译套件（Kit）**

1. 打开项目后，Qt Creator 会弹出 **配置项目（Configure Project）** 界面
2. 在左侧列表中选择一个可用的 **Kit**（编译套件）：
   - Windows 用户通常选择 `Desktop Qt 6.x.x MSVC2019 64bit` 或 `Desktop Qt 5.15.x MSVC2019 64bit`
   - 如果使用 MinGW，选择对应的 `MinGW` 套件
3. 确保 Kit 状态为绿色勾号（表示可用），然后点击 **配置项目（Configure Project）**

**第四步：编译与运行**

1. 等待 CMake 配置完成（底部进度条显示 "CMake 配置完成"）
2. 点击左下角的 **锤子图标（构建项目 / Build）**，或按快捷键 `Ctrl+B`
3. 编译完成后，点击 **绿色三角形（运行 / Run）**，或按快捷键 `Ctrl+R`
4. 程序将启动，默认加载示例 C++ 代码

> **注意**：如果编译过程中出现 "Qt6 not found" 错误，说明 Qt 组件未正确安装。请回到 Qt Online Installer 确认已安装 Qt 版本和对应模块。

### 通过命令行编译

如果你习惯使用命令行，也可以在项目根目录下执行：

```bash
# 创建构建目录
mkdir build && cd build

# 使用 CMake 配置（指定 Qt6 路径，按实际情况调整）
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.5.0/msvc2019_64"

# 编译（Windows 下使用 MSVC）
cmake --build . --config Release

# 或使用多线程编译
cmake --build . --config Release --parallel 8

# 运行
./PolyMemoryViz.exe
```

对于 Linux / macOS 用户：

```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/opt/Qt/6.5.0/gcc_64
cmake --build . --config Release
./PolyMemoryViz
```

---

## 配置 API Key

PolySee AI 助手功能需要 DeepSeek API Key。以下是配置步骤：

### 获取 DeepSeek API Key

1. 访问 [DeepSeek 开放平台](https://platform.deepseek.com/)
2. 注册账号并登录
3. 在控制台中选择 **API Keys** 页面
4. 点击 **创建 API Key**，复制生成的密钥（格式为 `sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx`）

### 配置 config.ini 文件

在 **PolyMemoryViz.exe 所在的同一目录**下（即编译输出的可执行文件旁边），创建一个名为 `config.ini` 的文本文件，内容如下：

```ini
[DeepSeek]
APIKey=sk-你的API密钥
```

**举例：**

```ini
[DeepSeek]
APIKey=sk-a1b2c3d4e5f6g7h8i9j0k1l2m3n4o5p6
```

### 验证配置

1. 启动 PolyMemoryViz
2. 点击工具栏上的 **"PolySee AI"** 按钮（或按 `F1`），打开 AI 助手面板
3. 如果面板底部状态栏显示 **"API Key: 已加载 (sk-a...p6)"**，说明配置成功
4. 如果显示 **"API Key: 未配置"**，请检查：
   - `config.ini` 文件名是否正确（注意不是 `config.ini.txt`）
   - 文件是否放在 exe 同目录下
   - `[DeepSeek]` 和 `APIKey=` 拼写是否正确
   - API Key 是否完整复制（无多余空格或换行）

### config.ini 位置说明

| 场景 | config.ini 放置位置 |
|------|-------------------|
| Qt Creator 中直接运行 | 编译输出目录（通常是 `build/Release/` 或 `build/Debug/`） |
| 直接双击 exe 运行 | exe 所在目录 |
| 命令行运行 | 当前工作目录或 exe 所在目录 |

> **提示**：如果在 Qt Creator 中运行，不确定 exe 的生成目录，可以在 Qt Creator 的 **项目（Projects）→ 构建设置（Build Settings）** 中查看 **构建目录（Build Directory）**。通常路径类似于 `.../build/v2.3.2-Desktop_Qt_6_5_0_MSVC2019_64bit-Release`。

---

## 使用说明

### 基本操作流程

1. **输入代码**：在左侧编辑器中输入或粘贴 C++ 代码（启动时会自动加载示例代码）
2. **解析与可视化**：点击工具栏的「**解析与可视化**」按钮，系统会分析代码并生成右侧可视化视图
3. **切换视图模式**：在右侧可视化区上方点击「继承树」「编译期」「运行期」按钮切换多态视图
4. **时间线步进**：使用底部的 ◀ Prev / Next ▶ 按钮或拖动滑块，逐步查看代码执行过程中的内存变化
5. **导出图片**：点击工具栏「导出图片」将当前视图保存为 PNG

### AI 助手使用

1. 点击工具栏「**PolySee AI**」或按 `F1` 打开 AI 面板
2. 在底部输入框中输入问题（如"为什么这里的虚析构函数很重要？"）
3. 按 `Enter` 发送（`Shift+Enter` 换行）
4. AI 会结合当前编辑器代码和运行时状态给出回答，并可自动联动右侧视图

### 内存图元交互

- **左键点击**内存图元：自动定位到源码对应位置
- **右键点击**内存图元：弹出菜单，可选「呼叫 PolySee 解释此区块」或「定位 / 闪烁此区块」

---

## 项目结构

```
v2.3.2/
├── CMakeLists.txt                  # CMake 构建配置
├── README.md                       # 本文件
├── ARCHITECTURE_REPORT.md          # 架构报告（详细设计说明）
├── POLYSEE_AI_PROTOCOL.md          # PolySee AI/UI 联动协议说明
└── src/
    ├── main.cpp                    # 应用入口
    ├── mainwindow.h / .cpp         # 主窗口（协调中心）
    ├── stepcontroller.h / .cpp     # 步骤控制器
    ├── model/
    │   └── parseddata.h            # 数据模型定义
    ├── editor/
    │   ├── codeeditor.h / .cpp     # 增强代码编辑器
    │   └── syntaxhighlighter.h/.cpp # C++ 语法高亮器
    ├── parser/
    │   └── cppparser.h / .cpp      # C++ 代码解析器
    ├── visualizer/
    │   ├── polymorphismview.h/.cpp  # 多态拓扑视图
    │   ├── memoryview.h / .cpp     # 内存布局视图
    │   └── graphitems.h / .cpp     # 可拖拽图元组件
    ├── assistant/
    │   ├── polyseeassistant.h/.cpp  # PolySee AI 聊天面板
    │   └── deepseekclient.h / .cpp # DeepSeek API 客户端
    └── theme/
        └── thememanager.h / .cpp   # 深色/浅色主题管理
```

---

## 常见问题

### Q: 编译时提示 "Qt6 not found" 或 "Qt5 not found"

**A:** 确保已正确安装 Qt，并在 CMake 配置时指定 Qt 路径。在 Qt Creator 中，检查 **编辑（Edit）→ 首选项（Preferences）→ Kits** 中是否已正确配置 Qt 版本和编译器。

### Q: 启动后 AI 面板显示 "API Key 未配置"

**A:** 参考上方 [配置 API Key](#配置-api-key) 章节。确保 `config.ini` 放在 exe 文件的同一目录下。

### Q: AI 助手回答 "网络请求失败"

**A:** 可能原因：
- 网络连接问题（需要访问 `api.deepseek.com`）
- 防火墙或代理阻止了 HTTPS 连接
- API Key 已过期或余额不足，请登录 [DeepSeek 平台](https://platform.deepseek.com/) 检查

### Q: 代码解析结果与预期不符

**A:** 当前解析器基于正则表达式实现，主要支持教学场景中常见的 C++ 代码模式。不支持模板元编程、宏展开、复杂的嵌套类型表达式。建议使用简洁、符合教学目的的代码片段以获得最佳体验。

### Q: 如何将视图导出为高清图片？

**A:** 使用视图右下角的 `+` 按钮放大到合适比例后，点击工具栏「导出图片」即可。缩放比例越高，导出的图片分辨率越高。

### Q: macOS / Linux 上能运行吗？

**A:** 项目代码完全跨平台。只需在对应平台上安装 Qt 和编译器，通过 CMake 构建即可。config.ini 的配置方式与 Windows 相同。

---

## 声明

本项目为北京大学程序设计实习课程的跨学科元学习组在AI辅助下编写，定位是教学工具和辅助编程工具，仅供学习和教育目的使用。

