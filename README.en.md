[简体中文](README.md) | English

# Silica

Silica is an embedded declarative UI framework for LeviLamina Minecraft Bedrock Edition client mods. An interface is described in a small `.sil` document, and a C++ runtime builds, lays out, and draws the widget tree directly into the render context your mod provides.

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
├── src/                   static library implementation
├── tests/                 host tests (parser, fallback loading, etc.)
├── build/Silica.lib       build output
└── SilicaTest/            reference mod: sample interface and host integration
```

## Requirements

| Item | Requirement |
| --- | --- |
| OS | Windows 10 / 11 x64 |
| Build tools | CMake 3.25+, Ninja, Visual Studio 2022 Build Tools (C++ toolchain) and LLVM (clang-cl) |
| Language standard | C++20 |
| Runtime library | Dynamic (`/MD`) |
| SDK | LeviLamina client SDK headers (`ll/api/...`, `mc/...`) plus the xmake package cache that provides their transitive headers |
| Game | Minecraft Bedrock client with a working LeviLamina installation (to run the sample mod) |

## Build

`CMakeLists.txt` builds the static library, the host tests, and the reference mod; there are no hand-written build scripts. From an **x64 Native Tools Command Prompt for VS 2022** (or any shell where `vcvars64` has been loaded), point CMake at the three dependency directories:

```bat
set SILICA_LEVILAMINA_DIR=D:\path\to\LeviLamina
set SILICA_LL_SDK_DIR=D:\path\to\LlSdkBuild
set SILICA_XMAKE_PACKAGES_DIR=%LOCALAPPDATA%\.xmake\packages

cmake --preset windows-clang-cl
cmake --build --preset windows-clang-cl
ctest --preset windows-clang-cl
```

The library is written to `build\Silica.lib`; `ctest` runs the parser and file-fallback tests. `clang-cl` is looked up on `PATH` (the LLVM bundled with VS or a standalone install); add `...\VC\Tools\Llvm\x64\bin` to `PATH` if it is missing.

To avoid exporting the variables every time, create a git-ignored `CMakeUserPresets.json` in the repository root:

```json
{
  "version": 6,
  "include": ["CMakePresets.json"],
  "configurePresets": [
    {
      "name": "local",
      "inherits": "windows-clang-cl",
      "cacheVariables": {
        "SILICA_LEVILAMINA_DIR": "D:/path/to/LeviLamina",
        "SILICA_LL_SDK_DIR": "D:/path/to/LlSdkBuild",
        "SILICA_XMAKE_PACKAGES_DIR": "D:/path/to/.xmake/packages"
      }
    }
  ]
}
```

Then use `cmake --preset local`, `cmake --build --preset local`, and `ctest --preset local`.

The reference mod is not built by default. Enable it to get a packaged copy in `build\dist\SilicaTest\` (DLL, `manifest.json`, and `ui`):

```bat
cmake --preset windows-clang-cl -DSILICA_BUILD_SILICATEST=ON
cmake --build --preset windows-clang-cl
```

Copy that directory into `<instance>/mods/SilicaTest/`, start the game, and press `P` in a world to open the panel.

The MSVC ABI and the runtime library settings must match between Silica and your mod; a mismatch crashes at load time or when widget pointers cross the boundary.

## Documentation

The bilingual documentation (Chinese by default, English under `/en/`) is maintained in the [Silica-docs](https://github.com/wuqinlanjian/Silica-docs) repository. It covers the DSL tutorial, the widget reference, C++ integration, and troubleshooting.

## License

MIT. See [LICENSE](LICENSE).
