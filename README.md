简体中文 | [English](README.en.md)

# Silica 1.0.2

Silica 是面向 LeviLamina Minecraft 基岩版客户端模组的声明式 UI 框架。多个模组共用一个 Silica DLL 前置，各自维护独立的 UI 上下文。界面写在 `.sil` 文档里，由 C++ 运行时构建控件树、完成布局，并直接绘制到模组提供的渲染上下文。

```sil
Container {
    layout: vertical;
    width: 320;
    height: 120;
    padding: 12;
    background: #0F1215F2;
    border: 1 solid #353A40;

    Label {
        text: "Silica 已加载";
        height: 18;
        color: #D9F2D9;
    }

    Button {
        text: "点我";
        width: 96;
        height: 24;
        onClick: "hello_click";
    }
}
```

Silica 不是 JSON-UI 的封装，也不是网页视图：控件树由它自己布局和绘制，只复用游戏的字体、纹理与渲染通道。

## 特性

- **声明式界面**：节点加属性描述界面，布局由容器规则计算，不手写像素坐标。
- **响应式绑定**：`@key` 读取 `DataStore`，数据变化后重新求值并刷新控件。
- **事件脚本**：`onClick: { @count = @count + 1; }` 直接在文档里修改变量；复杂逻辑交给 C++ 命名回调。
- **组件复用**：`Component` 定义带参数的子树，`Slot` 接收调用方传入的子节点。
- **样式系统**：`Var` 常量与 `Style`（支持 `extends`、`class`），行内属性优先。
- **列表与装饰**：`ForEach` 由数组生成行，`Part` 在控件盒内叠加装饰层。
- **动画**：`@keyframes`、`transition`，滑块与列表带平滑插值。
- **内置控件**：`Container`、`Panel`、`Label`、`Button`、`Image`、`ScrollView`、`Checkbox`、`Slider`、`TextBox`、`Dropdown`、`ForEach`、`Part`。
- **可诊断加载**：编译错误带文件、行号与列号；文档损坏时回退到内置界面，不打断游戏。

## 仓库结构

```text
Silica/
├── CMakeLists.txt         构建脚本（CMake）
├── CMakePresets.json      clang-cl + Ninja 预设
├── include/silica/        公开头文件（Silica.h、Widget.h、UICompiler.h …）
├── src/                   共享运行时与 LeviLamina 入口
├── tests/                 宿主测试（解析器、回退加载、上下文隔离）
├── build/dist/Silica/     前置模组（Silica.dll、manifest.json）
├── build/sdk/             开发包（头文件、导入库、CMake 配置）
└── SilicaTest/            参考模组：示例界面与宿主接入
```

## 环境要求

| 项目 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 x64 |
| 构建工具 | CMake 3.25+、Ninja、Visual Studio 2022 Build Tools（含 C++ 工具链）与 LLVM（clang-cl） |
| 语言标准 | C++20 |
| 运行库 | 动态运行库（`/MD`） |
| SDK | LeviLamina 客户端头文件（`ll/api/...`、`mc/...`）、`LeviLamina.lib` 及提供传递依赖和 `fmt.lib` 的 xmake 包缓存 |
| 游戏 | Minecraft 基岩版客户端与可用的 LeviLamina（运行示例模组时需要） |

## 构建

默认构建 Silica 前置和宿主测试，参考模组可选。先在 **x64 Native Tools Command Prompt for VS 2022**（或任何已加载 `vcvars64` 的终端）中把三个依赖目录告诉 CMake：

```bat
set "SILICA_LEVILAMINA_DIR=%CD%\..\LeviLamina"
set "SILICA_LL_SDK_DIR=%CD%\..\LlSdkBuild"
set SILICA_XMAKE_PACKAGES_DIR=%LOCALAPPDATA%\.xmake\packages

cmake --preset windows-clang-cl
cmake --build --preset windows-clang-cl
ctest --preset windows-clang-cl
```

`ctest` 使用渲染替身验证解析器、文件回退和多模组上下文隔离，不启动游戏。`clang-cl` 默认从 `PATH` 查找（VS 自带 LLVM 或单独安装均可），找不到时把 `...\VC\Tools\Llvm\x64\bin` 加进 `PATH` 即可。

不想每次设置环境变量时，在仓库根目录新建 `CMakeUserPresets.json`（已被 git 忽略），继承默认预设并填好本机路径：

```json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "local",
      "inherits": "windows-clang-cl",
      "cacheVariables": {
        "SILICA_LEVILAMINA_DIR": "${sourceDir}/../LeviLamina",
        "SILICA_LL_SDK_DIR": "${sourceDir}/../LlSdkBuild",
        "SILICA_XMAKE_PACKAGES_DIR": "$env{LOCALAPPDATA}/.xmake/packages"
      }
    }
  ]
}
```

之后改用 `cmake --preset local`、`cmake --build build`、`ctest --test-dir build`。

## 安装前置与示例

需要示例时，启用 `SILICA_BUILD_SILICATEST` 并重新构建。最后一条命令将构建产物整理到独立目录，不会写入游戏实例：

```bat
cmake --preset windows-clang-cl -DSILICA_BUILD_SILICATEST=ON
cmake --build --preset windows-clang-cl
cmake --install build --prefix build/release
```

| `build/release/` 下的目录 | 用途 |
| --- | --- |
| `Silica/`（Runtime） | 整个复制到 `<实例>/mods/Silica/`。每个实例只装一份，不要把 `Silica.dll` 复制到各消费模组中。 |
| `SilicaTest/`（Demo，可选） | 连同 `manifest.json` 和 `ui/` 复制到 `<实例>/mods/SilicaTest/`。进入世界后按 `P` 打开面板，按 `F5` 重载。 |
| `sdk/`（SDK） | 仅供开发，保留在游戏目录之外。`lib/Silica.lib` 是 DLL 导入库，不是静态实现。 |

运行 `cpack --config build/CPackConfig.cmake` 可在 `build/packages/1.0.2/` 下分别生成 `Silica-1.0.2-windows-x64.zip`、`Silica-SDK-1.0.2-windows-x64.zip` 和 `SilicaTest-1.0.2-windows-x64.zip`（仅启用示例时）。前置和示例可直接解压到 `mods/`。

## 在其他模组中使用

Silica 是被动前置（`passive: true`），由 LeviLamina 按依赖加载。把以下依赖合并到消费模组的 `manifest.json` 中：

```json
{
  "dependencies": [{ "name": "Silica", "version": "1.0.2" }]
}
```

配置消费工程时用 `-DSilica_DIR=<SDK目录>` 指向含 `SilicaConfig.cmake` 的目录。可从 `<silica/Version.h>` 读取 `SILICA_VERSION_STRING`。保留模组自己的 LeviLamina 客户端 SDK、传递依赖和内存运算符，使用与前置匹配的 x64 MSVC ABI、clang-cl、C++20 和 `/MD`。不要定义 `SILICA_BUILDING_DLL`。

```cmake
find_package(Silica 1.0.2 EXACT CONFIG REQUIRED)
target_link_libraries(MyMod PRIVATE Silica::Silica)
```

每个模组持有一个 `silica::Context`，加载时传入**本模组目录的 UTF-8 路径**。在每个使用 Silica 的回调（包括加载、渲染、键鼠和工作线程回调）开头选择该上下文：

```cpp
#include <silica/Context.h>
#include <optional>

static std::optional<silica::Context> ui;

void loadUi(std::string modDirUtf8) {
    silica::ContextScope scope(ui.emplace(modDirUtf8));
    // 在这里注册回调、加载相对于本模组目录的界面。
}

void renderUi() {
    silica::ContextScope scope(ui.value());
    // 绘制本模组的控件树。
}
```

`ContextScope` 只影响当前线程，嵌套退出时恢复上一上下文。未选择时使用进程共享的默认上下文，数据、回调和文档不会按模组隔离。卸载时先注销事件并等待回调结束，释放外部控件引用；所有作用域退出后，在模组 DLL 卸载前调用 `ui.reset()`。完整示例见 `SilicaTest/src/main.cpp` 与 `SilicaTest/src/TestOverlay.cpp`。

## 文档

中英文文档（默认中文，英文位于 `/en/`）维护在 [Silica-docs](https://github.com/wuqinlanjian/Silica-docs) 仓库，覆盖 DSL 教程、控件参考、C++ 集成与故障排查。

## 许可证

MIT，见 [LICENSE](LICENSE)。
