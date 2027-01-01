[简体中文](README.md) | English

# Silica 1.0.2

Silica is a declarative UI framework for LeviLamina Minecraft Bedrock Edition client mods. Mods share one Silica DLL but each owns its own UI context. A C++ runtime reads your `.sil` document, builds and lays out the widget tree, and draws it directly into the render context your mod provides.

```sil
Container {
    layout: vertical;
    width: 320;
    height: 120;
    padding: 12;
    background: #0F1215F2;
    border: 1 solid #353A40;

    Label {
        text: "Silica loaded";
        height: 18;
        color: #D9F2D9;
    }

    Button {
        text: "Click me";
        width: 96;
        height: 24;
        onClick: "hello_click";
    }
}
```

Silica is not a wrapper around the game's JSON-UI and not a web view: it lays out and draws the tree itself, reusing only the game's fonts, textures, and render passes.

## Features

- **Declarative interfaces** — nodes and properties; layout comes from container rules, no hand-written pixel coordinates.
- **Reactive bindings** — `@key` reads from the `DataStore`, and a change re-evaluates the bound property.
- **Event scripts** — `onClick: { @count = @count + 1; }` runs in the document; complex logic goes to named C++ callbacks.
- **Components** — parameterized subtrees with `Slot`, plus `Var` constants and `Style` blocks with `extends` / `class`.
- **Lists and decoration** — `ForEach` renders arrays, `Part` overlays decoration layers inside a widget box.
- **Animation** — `@keyframes`, `transition`, and smooth interpolation for sliders and lists.
- **Built-in widgets** — `Container`, `Panel`, `Label`, `Button`, `Image`, `ScrollView`, `Checkbox`, `Slider`, `TextBox`, `Dropdown`, `ForEach`, `Part`.
- **Diagnosable loading** — compile errors carry file, line, and column; a broken document falls back to an embedded interface instead of interrupting the game.

## Repository layout

```text
Silica/
├── CMakeLists.txt         build script (CMake)
├── CMakePresets.json      clang-cl + Ninja presets
├── include/silica/        public headers (Silica.h, Widget.h, UICompiler.h ...)
├── src/                   shared runtime and LeviLamina entry points
├── tests/                 host tests (parser, fallback loading, context isolation)
├── build/dist/Silica/     runtime mod (Silica.dll, manifest.json)
├── build/sdk/             headers, import library, and CMake config
└── SilicaTest/            reference mod: sample interface and host integration
```

## Requirements

| Item | Requirement |
| --- | --- |
| OS | Windows 10 / 11 x64 |
| Build tools | CMake 3.25+, Ninja, Visual Studio 2022 Build Tools (C++ toolchain) and LLVM (clang-cl) |
| Language standard | C++20 |
| Runtime library | Dynamic (`/MD`) |
| SDK | LeviLamina client headers (`ll/api/...`, `mc/...`), `LeviLamina.lib`, and the xmake package cache for transitive dependencies and `fmt.lib` |
| Game | Minecraft Bedrock client with a working LeviLamina installation (to run the sample mod) |

## Build

The default build includes the Silica runtime mod and host tests. The reference mod is optional. From an **x64 Native Tools Command Prompt for VS 2022** (or any shell where `vcvars64` has been loaded), point CMake at the three dependency directories:

```bat
set "SILICA_LEVILAMINA_DIR=%CD%\..\LeviLamina"
set "SILICA_LL_SDK_DIR=%CD%\..\LlSdkBuild"
set SILICA_XMAKE_PACKAGES_DIR=%LOCALAPPDATA%\.xmake\packages

cmake --preset windows-clang-cl
cmake --build --preset windows-clang-cl
ctest --preset windows-clang-cl
```

`ctest` uses a stub renderer to test parsing, file fallback, and context isolation across mods without launching the game. `clang-cl` is looked up on `PATH` (the LLVM bundled with VS or a standalone install); add `...\VC\Tools\Llvm\x64\bin` to `PATH` if it is missing.

To avoid exporting the variables every time, create a git-ignored `CMakeUserPresets.json` in the repository root:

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

Then run `cmake --preset local`, `cmake --build build`, and `ctest --test-dir build`.

## Install the runtime and demo

To include the demo, enable `SILICA_BUILD_SILICATEST` and rebuild. The last command stages the files in a separate directory without touching the game instance:

```bat
cmake --preset windows-clang-cl -DSILICA_BUILD_SILICATEST=ON
cmake --build --preset windows-clang-cl
cmake --install build --prefix build/release
```

| Directory under `build/release/` | Use |
| --- | --- |
| `Silica/` (Runtime) | Copy the entire directory to `<instance>/mods/Silica/` once per instance. Do not bundle `Silica.dll` with each consumer. |
| `SilicaTest/` (Demo, optional) | Copy it to `<instance>/mods/SilicaTest/`, including `manifest.json` and `ui/`. In a world, press `P` to open the panel and `F5` to reload it. |
| `sdk/` (SDK) | For developers only. Keep it outside the game directory. `lib/Silica.lib` is the DLL import library, not a static implementation. |

Run `cpack --config build/CPackConfig.cmake` to create `Silica-1.0.2-windows-x64.zip`, `Silica-SDK-1.0.2-windows-x64.zip`, and `SilicaTest-1.0.2-windows-x64.zip` (if enabled) under `build/packages/1.0.2/`. Extract the runtime and demo archives directly into `mods/`.

## Use Silica in another mod

Silica is a passive mod (`passive: true`). LeviLamina loads it on demand. Merge this dependency into your mod's `manifest.json`:

```json
{
  "dependencies": [{ "name": "Silica", "version": "1.0.2" }]
}
```

Configure your project with `-DSilica_DIR=<SDK-directory>`, pointing to the directory containing `SilicaConfig.cmake`. `<silica/Version.h>` exposes `SILICA_VERSION_STRING`. Keep your mod's LeviLamina client SDK, transitive dependencies, and memory operators. Match the runtime's x64 MSVC ABI, clang-cl, C++20, and `/MD` settings. Do not define `SILICA_BUILDING_DLL`.

```cmake
find_package(Silica 1.0.2 EXACT CONFIG REQUIRED)
target_link_libraries(MyMod PRIVATE Silica::Silica)
```

Own one `silica::Context` per mod. At load time, pass **your mod's directory as a UTF-8 string**. Select that context at the start of every callback that uses Silica, including load, render, input, and worker-thread callbacks:

```cpp
#include <silica/Context.h>
#include <optional>

static std::optional<silica::Context> ui;

void loadUi(std::string modDirUtf8) {
    silica::ContextScope scope(ui.emplace(modDirUtf8));
    // Register handlers and load UI files relative to this mod's directory.
}

void renderUi() {
    silica::ContextScope scope(ui.value());
    // Draw this mod's widget tree.
}
```

`ContextScope` only affects the calling thread. Nested scopes restore the previous context on exit. Without a scope, mods share the process-wide default context, including its data, callbacks, and documents. To unload, unregister listeners, wait for callbacks to finish, and release external widget references. Once all scopes have exited, call `ui.reset()` before unloading your DLL. See `SilicaTest/src/main.cpp` and `SilicaTest/src/TestOverlay.cpp` for the complete example.

## Documentation

The bilingual documentation (Chinese by default, English under `/en/`) is maintained in the [Silica-docs](https://github.com/wuqinlanjian/Silica-docs) repository. It covers the DSL tutorial, the widget reference, C++ integration, and troubleshooting.

## License

MIT. See [LICENSE](LICENSE).
