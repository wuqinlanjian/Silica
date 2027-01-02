简体中文 | [English](README.en.md)

# Silica 1.0.3

Silica 是一套面向 Minecraft 基岩版客户端模组的声明式 UI 框架，基于 [LeviLamina](https://github.com/LiteLDev/LeviLamina) 开发，支持 Windows x64 平台。

界面布局、控件样式和事件绑定均可在 `.sil` 文件中定义。Silica 根据界面定义构建控件树、计算布局，并使用游戏提供的字体和纹理绘制控件。模组通过 C++ API 提供渲染上下文、更新数据和处理界面事件。

[在线文档](https://silica.feather.qzz.io/) · [发行版本](https://github.com/wuqinlanjian/Silica/releases/tag/v1.0.3) · [示例模组](SilicaTest/)

## 主要特性

- **布局与控件**：支持水平和垂直布局，内置按钮、文本框、滑块、进度条、下拉列表、滚动视图等控件。
- **数据绑定**：通过 `@key` 引用 `DataStore` 中的数据，数据变化时自动更新关联的控件属性。
- **事件处理**：支持在 `.sil` 文件中编写事件脚本，或通过名称调用模组注册的 C++ 回调。
- **组件与样式**：支持参数化组件、插槽、样式继承及基于数组的列表生成。
- **动画与过渡**：通过 `@keyframes` 定义关键帧动画，通过 `transition` 设置属性过渡效果。
- **上下文隔离**：多个模组共用一份 Silica 运行库，各自管理界面文档、数据和事件回调。

## 界面示例

以下示例节选自 [SilicaTest 的光影包选择界面](SilicaTest/ui/panel.sil)，省略了部分样式属性。

```sil
Button {
    text: @shaders_on ? "光影：已启用" : "光影：已关闭";
    width: 304;
    height: 18;
    onClick: { @shaders_on = !@shaders_on; };
}
```

按钮的 `text` 属性绑定到 `@shaders_on`。单击按钮时，`onClick` 脚本切换该变量的值，按钮文本随之更新。模组也可在 C++ 中调用 `silica::DataStore::Set("shaders_on", true)` 更新同一状态。

### 原生进度条（1.0.3 新增）

`ProgressBar` 用于显示任务进度。它只读取数据，不接收拖动或键盘输入；需要玩家调节数值时，请使用 `Slider`。

```sil
ProgressBar {
    width: 308;
    height: 6;
    min: 0;
    max: 100;
    value: @apply_progress;
    track-color: #00000080;
    fill-color: #6CC349;
    border-radius: 3;
}
```

在模组的 UI 上下文中调用 `silica::DataStore::Set("apply_progress", 75)`，进度条就会填满四分之三。要同时显示百分比，可将 `Label` 的 `text` 设为 `"{{@apply_progress}}%"`。

- `min`、`max` 和 `value` 默认分别为 `0`、`100` 和 `0`，均可绑定数据。显示比例限制在 0–100%，不改写原始值；`max <= min` 时只显示空轨道。
- `direction` 可设为 `right`（默认）、`left`、`up` 或 `down`。`track-color` 设置轨道背景，`fill-color` 设置已完成部分，两者均支持纯色和 `linear-gradient(...)`。
- 也可直接在 C++ 中创建 [SilicaProgressBar](include/silica/ProgressBar.h)，用 `SetValue()` 更新数值，用 `Fraction()` 读取 0–1 的显示比例。

## 安装

运行环境为已安装 LeviLamina 的 Minecraft 基岩版客户端（Windows x64）。[发行页面](https://github.com/wuqinlanjian/Silica/releases/tag/v1.0.3) 提供以下三个独立的压缩包：

| 组件 | 说明 | 解压位置 |
| --- | --- | --- |
| [Silica](https://github.com/wuqinlanjian/Silica/releases/download/v1.0.3/Silica-1.0.3-windows-x64.zip) | 前置模组，提供共享运行库 | 实例的 `mods/` 目录 |
| [SilicaTest](https://github.com/wuqinlanjian/Silica/releases/download/v1.0.3/SilicaTest-1.0.3-windows-x64.zip) | 示例模组，依赖 Silica，可选安装 | 实例的 `mods/` 目录 |
| [Silica SDK](https://github.com/wuqinlanjian/Silica/releases/download/v1.0.3/Silica-SDK-1.0.3-windows-x64.zip) | 开发包，包含头文件、导入库和 CMake 配置 | 游戏目录之外 |

作为其他模组的前置使用时，只需安装 Silica。解压后应保留 `mods/Silica/Silica.dll` 和 `mods/Silica/manifest.json` 的目录结构。Silica 由 LeviLamina 按依赖关系加载，每个实例只需安装一份。

### 示例模组

SilicaTest 以光影包选择面板为例，演示列表滚动、选中状态和事件处理。单击“应用”可查看约两秒的模拟进度，进度条和百分比同步更新。再次单击会从头开始。示例不会实际加载光影包。

进入世界后，按 **P** 打开面板，按 **Esc** 关闭。修改 `mods/SilicaTest/ui/panel.sil` 后，在面板打开时按 **F5** 即可重新加载界面，无需重新编译模组。若重载失败，Silica 会保留上一次成功加载的界面，错误信息记录在 `mods/SilicaTest/SilicaTest.log` 中。

## 模组接入

### 依赖声明与 SDK 配置

将以下依赖项添加到模组 `manifest.json` 的 `dependencies` 数组中，完整示例见 [SilicaTest 的模组清单](SilicaTest/manifest.json)。

```json
{
  "dependencies": [{ "name": "Silica", "version": "1.0.3" }]
}
```

配置 CMake 时，通过 `-DSilica_DIR=<解压路径>/sdk` 指定 `SilicaConfig.cmake` 所在目录。在定义模组目标后链接 `Silica::Silica`，其中 `MyMod` 为模组的目标名称：

```cmake
find_package(Silica 1.0.3 EXACT CONFIG REQUIRED)
target_link_libraries(MyMod PRIVATE Silica::Silica)
```

`Silica.lib` 为 DLL 导入库。发布模组时应包含所需的 `.sil` 文件，`Silica.dll` 由前置模组提供，无需重复分发。

### 上下文与界面加载

每个模组持有一个 `silica::Context`，创建时传入模组目录的 UTF-8 路径。界面文件的相对路径以该目录为基准。

以下代码以 `ui/panel.sil` 中定义的按钮为例，演示如何在模组加载时初始化界面，并在游戏的 UI 渲染回调中绘制控件：

```cpp
#include <silica/Silica.h>
#include <optional>
#include <string>

static std::optional<silica::Context> modUi;

void loadUi(std::string const& modDirUtf8) {
    silica::ContextScope scope(modUi.emplace(modDirUtf8));
    silica::DataStore::Set("shaders_on", true);
    silica::Silica::CompileFile("ui/panel.sil", R"(Label { text: "UI unavailable"; height: 18; })");
}

void drawUi(MinecraftUIRenderContext& screen) {
    if (!modUi) return;
    silica::ContextScope scope(*modUi);
    if (auto root = silica::Silica::CurrentUI("ui/panel.sil")) {
        root->Update();
        root->Render(screen);
        silica::FlushDraws(screen);
    }
}
```

`CompileFile` 的第二个参数指定首次加载失败时使用的备用界面。文件修改后，可通过 `silica::Silica::ReloadUI("ui/panel.sil")` 重新加载。

键鼠输入由模组转发给 Silica。输入处理、焦点管理及 C++ 事件回调的注册方式见 [TestOverlay.cpp](SilicaTest/src/TestOverlay.cpp)，模组的加载与卸载流程见 [main.cpp](SilicaTest/src/main.cpp)。

### 上下文生命周期

- `ContextScope` 仅作用于当前线程。所有使用 Silica 的回调（包括渲染、输入和工作线程回调）均需在入口处选择对应的上下文。
- 退出作用域后恢复上一个上下文。未指定上下文时，各模组共用进程的默认上下文，数据和回调不再隔离。
- 卸载模组时，先注销事件监听器，等待回调结束并释放外部控件引用。所有作用域退出后，在模组 DLL 卸载前调用 `modUi.reset()`。

## 从源码构建

### 环境要求

| 项目 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 x64 |
| 构建工具 | CMake 3.25+、Ninja、Visual Studio 2022 C++ 构建工具、LLVM（`clang-cl`） |
| 编译配置 | x64 MSVC ABI、C++20、动态运行库（`/MD`） |
| 依赖 | LeviLamina 源码、客户端 SDK 及包含 `fmt.lib` 等依赖的 xmake 包缓存 |

使用 SDK 开发模组时，无需从源码构建 Silica。模组应使用与运行库一致的编译配置，保留自身的 LeviLamina 客户端 SDK、传递依赖和内存运算符，且不应定义 `SILICA_BUILDING_DLL`。

### 构建与测试

在 **x64 Native Tools Command Prompt for VS 2022** 中进入仓库根目录，确认 `clang-cl` 位于 `PATH` 中，并根据本地环境调整以下路径：

```bat
set "SILICA_LEVILAMINA_DIR=%CD%\..\LeviLamina"
set "SILICA_LL_SDK_DIR=%CD%\..\LlSdkBuild"
set "SILICA_XMAKE_PACKAGES_DIR=%LOCALAPPDATA%\.xmake\packages"

cmake --preset windows-clang-cl -DSILICA_BUILD_SILICATEST=ON
cmake --build --preset windows-clang-cl
ctest --preset windows-clang-cl
cmake --install build --prefix build/release
```

三个环境变量分别指向 LeviLamina 源码目录（含 `src/` 和 `src-client/`）、客户端 SDK 目录（含 `include/` 和 `LeviLamina.lib`）及 xmake 包缓存目录。也可在 `CMakeUserPresets.json` 中继承 [windows-clang-cl 预设](CMakePresets.json)，将上述路径保存为本地配置。

默认构建前置模组和测试。启用 `SILICA_BUILD_SILICATEST` 后将同时构建示例模组。`ctest` 用于验证解析器、进度条的数据绑定与绘制指令、文件加载回退和多模组上下文隔离，无需启动游戏。

`cmake --install` 将构建产物安装至 `build/release/`，不修改游戏目录。执行 `cpack --config build/CPackConfig.cmake` 可在 `build/packages/1.0.3/` 下分别生成前置模组、SDK 和示例模组（如已启用）的 ZIP 包。

## 文档

[界面语法](https://silica.feather.qzz.io/dsl/) · [控件参考](https://silica.feather.qzz.io/widgets/) · [文档仓库](https://github.com/wuqinlanjian/Silica-docs)

## 许可证

本项目采用 [MIT 许可证](LICENSE)。
