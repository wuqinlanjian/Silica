[简体中文](README.md) | English

# Silica 1.0.3

Silica is a declarative UI framework for [LeviLamina](https://github.com/LiteLDev/LeviLamina) client mods in Minecraft Bedrock Edition on Windows x64.

The `.sil` format defines layouts, widget styles, and event bindings. Silica builds the widget tree, computes its layout, and draws the widgets using the game's fonts and textures. Mods use the C++ API to supply the render context, update data, and handle UI events.

[Documentation](https://silica.feather.qzz.io/en/) · [Release](https://github.com/wuqinlanjian/Silica/releases/tag/v1.0.3) · [Sample mod](SilicaTest/)

## Features

- **Layout and widgets:** Horizontal and vertical layouts with built-in buttons, text boxes, sliders, progress bars, dropdowns, scroll views, and other controls.
- **Data binding:** Expressions reference `DataStore` entries using `@key`. Changes to an entry update the associated widget properties automatically.
- **Event handling:** Events can run inline scripts or invoke named C++ callbacks registered by the mod.
- **Components and styles:** Parameterized components, slots, style inheritance, and lists generated from arrays.
- **Animation:** `@keyframes` defines keyframe animations, and `transition` controls how properties change over time.
- **Context isolation:** Mods share the Silica runtime while maintaining separate documents, data, and event handlers.

## UI example

The following excerpt from [SilicaTest's shader pack panel](SilicaTest/ui/panel.sil) omits some style properties and translates the button labels into English.

```sil
Button {
    text: @shaders_on ? "Shaders: On" : "Shaders: Off";
    width: 304;
    height: 18;
    onClick: { @shaders_on = !@shaders_on; };
}
```

The button's `text` property is bound to `@shaders_on`. The `onClick` script toggles the value, which updates the label. The mod can also update the same value from C++ with `silica::DataStore::Set("shaders_on", true)`.

### Native progress bar (new in 1.0.3)

Use `ProgressBar` to display task progress. It reads data without handling drags or keyboard input. Use `Slider` instead if players should be able to change the value.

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

Calling `silica::DataStore::Set("apply_progress", 75)` in the mod's UI context fills three quarters of the bar. To show the percentage alongside it, set a `Label`'s `text` to `"{{@apply_progress}}%"`.

- `min`, `max`, and `value` default to `0`, `100`, and `0`. All three support bindings. The bar clamps the displayed fraction to 0–100% without changing the input. If `max <= min`, the track stays empty.
- `direction` accepts `right` (default), `left`, `up`, or `down`. Set `track-color` for the background and `fill-color` for the completed portion. Both accept solid colors and `linear-gradient(...)`.
- In C++, construct a [SilicaProgressBar](include/silica/ProgressBar.h), call `SetValue()` to update it, and use `Fraction()` to read the displayed fraction from 0 to 1.

## Installation

Silica requires a Minecraft Bedrock client with LeviLamina installed on Windows x64. The [release page](https://github.com/wuqinlanjian/Silica/releases/tag/v1.0.3) provides three separate archives:

| Component | Description | Extraction directory |
| --- | --- | --- |
| [Silica](https://github.com/wuqinlanjian/Silica/releases/download/v1.0.3/Silica-1.0.3-windows-x64.zip) | Shared runtime mod | The instance's `mods/` directory |
| [SilicaTest](https://github.com/wuqinlanjian/Silica/releases/download/v1.0.3/SilicaTest-1.0.3-windows-x64.zip) | Optional sample mod requiring Silica | The instance's `mods/` directory |
| [Silica SDK](https://github.com/wuqinlanjian/Silica/releases/download/v1.0.3/Silica-SDK-1.0.3-windows-x64.zip) | Headers, import library, and CMake configuration | Outside the game directory |

Only the runtime is required to run mods that depend on Silica. Extract the archive so that `mods/Silica/Silica.dll` and `mods/Silica/manifest.json` are in place. LeviLamina loads Silica on demand. A single installation serves all mods in the same instance.

### Sample mod

SilicaTest demonstrates scrolling, selection state, and event handling in a shader pack selection panel. Click **应用** (Apply) to run a two-second simulation. The bar and percentage update together. Click again to restart. The demo does not load shader packs.

In a world, press **P** to open the panel and **Esc** to close it. After editing `mods/SilicaTest/ui/panel.sil`, press **F5** while the panel is open to reload the UI without recompiling the mod. If the reload fails, Silica retains the last working UI. SilicaTest writes diagnostics to `mods/SilicaTest/SilicaTest.log`.

## Mod integration

### Dependency and SDK configuration

Add the following entry to the `dependencies` array in the mod's `manifest.json`. See [SilicaTest's manifest](SilicaTest/manifest.json) for a complete example.

```json
{
  "dependencies": [{ "name": "Silica", "version": "1.0.3" }]
}
```

Set `-DSilica_DIR=<extraction-path>/sdk` to the directory containing `SilicaConfig.cmake`. Link the mod target (`MyMod` in this example) against `Silica::Silica`:

```cmake
find_package(Silica 1.0.3 EXACT CONFIG REQUIRED)
target_link_libraries(MyMod PRIVATE Silica::Silica)
```

`Silica.lib` is the DLL import library. The mod package should include its `.sil` files. The separately installed runtime provides `Silica.dll`.

### Contexts and UI loading

Each mod owns a `silica::Context` initialized with the UTF-8 path to its directory. Silica resolves relative UI paths against this directory.

The following example assumes that `ui/panel.sil` contains the button defined above. It initializes the UI when the mod loads and draws the widget in the game's UI render callback:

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

The second argument to `CompileFile` supplies a fallback UI if the initial load fails. Call `silica::Silica::ReloadUI("ui/panel.sil")` to read the file again.

The mod forwards mouse and keyboard events to Silica. [TestOverlay.cpp](SilicaTest/src/TestOverlay.cpp) covers input handling, focus management, and C++ callback registration. [main.cpp](SilicaTest/src/main.cpp) shows the mod's load and unload sequence.

### Context lifetime

- `ContextScope` selects a context on the calling thread only. Each callback that uses Silica must enter a scope, including render, input, and worker-thread callbacks.
- Leaving a scope restores the previous context. Without a scope, mods share the process-wide default context, including its data and callbacks.
- During shutdown, unregister listeners, wait for callbacks to finish, and release external widget references. Call `modUi.reset()` after all scopes have exited and before unloading the mod DLL.

## Building from source

### Requirements

| Item | Requirement |
| --- | --- |
| Operating system | Windows 10 / 11 x64 |
| Build tools | CMake 3.25+, Ninja, Visual Studio 2022 C++ Build Tools, LLVM (`clang-cl`) |
| Compiler settings | x64 MSVC ABI, C++20, dynamic runtime (`/MD`) |
| Dependencies | LeviLamina source tree, client SDK, and xmake package cache containing `fmt.lib` and transitive dependencies |

Mods using the SDK do not need to build Silica from source. They should match the runtime's compiler settings, retain their own LeviLamina client SDK, transitive dependencies, and memory operators, and leave `SILICA_BUILDING_DLL` undefined.

### Build and test

Open an **x64 Native Tools Command Prompt for VS 2022** in the repository root. Ensure that `clang-cl` is on `PATH` and adjust the following paths for the local environment:

```bat
set "SILICA_LEVILAMINA_DIR=%CD%\..\LeviLamina"
set "SILICA_LL_SDK_DIR=%CD%\..\LlSdkBuild"
set "SILICA_XMAKE_PACKAGES_DIR=%LOCALAPPDATA%\.xmake\packages"

cmake --preset windows-clang-cl -DSILICA_BUILD_SILICATEST=ON
cmake --build --preset windows-clang-cl
ctest --preset windows-clang-cl
cmake --install build --prefix build/release
```

The three paths point to the LeviLamina checkout (`src/` and `src-client/`), the client SDK (`include/` and `LeviLamina.lib`), and the xmake package cache (`fmt.lib` and other dependencies). To save these paths locally, inherit the [windows-clang-cl preset](CMakePresets.json) in `CMakeUserPresets.json`.

The default build includes the runtime and tests. `-DSILICA_BUILD_SILICATEST=ON` adds the sample mod. `ctest` checks parsing, progress bar bindings and draw calls, fallback loading, and context isolation across mods without launching Minecraft.

The install step stages the files in `build/release/` without modifying the game directory. Run `cpack --config build/CPackConfig.cmake` to create separate ZIP archives for the runtime, SDK, and sample mod (if enabled) under `build/packages/1.0.3/`.

## Documentation

[UI syntax](https://silica.feather.qzz.io/en/dsl/) · [Widget reference](https://silica.feather.qzz.io/en/widgets/) · [Documentation source](https://github.com/wuqinlanjian/Silica-docs)

## License

Silica is distributed under the [MIT license](LICENSE).
