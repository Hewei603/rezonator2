# reZonator / RezoAI

## English

### About

This repository is a modified version of **reZonator**, an open-source, cross-platform application for designing laser resonators and calculating Gaussian beam / ray-vector propagation in optical systems.

This fork adds:

- Dark / light theme switching from `View -> Dark Theme`
- Slider-based parameter editing for schema parameters
- Live recalculation while parameters are adjusted
- `Chat with RezoAI`, an experimental AI-provider window for assisted resonator design and tuning
- A guarded `Schemas/` workflow: RezoAI only modifies `.rez` files opened from the repository-level `Schemas` folder

The original reZonator project is available at:

- Website: http://rezonator.orion-project.org
- Upstream repository: https://github.com/orion-project/rezonator2

### RezoAI

Open a `.rez` file from the `Schemas/` folder, then use `Utils -> Chat with RezoAI`.

The RezoAI window can send the current optical schema context to an OpenAI-compatible chat-completions provider. The context includes:

- Current `.rez` file path
- Schema type
- Wavelength
- Elements and parameters
- Stability status
- Live beam-radius calculation results

The AI provider is expected to return structured JSON actions. The application validates and applies those actions to the current in-memory schema, then triggers recalculation so open plots such as caustic and stability maps can update.

Supported action types currently include:

- `set_param`
- `add_element`
- `delete_element`
- `set_trip_type`
- `evaluate`

Provider configuration can be entered in the RezoAI window:

- Provider URL
- Model
- API Key

The API key field is hidden by default and can be shown or hidden with the `Show / Hide` button.

You can also provide defaults through environment variables:

```text
REZOAI_BASE_URL
REZOAI_MODEL
REZOAI_API_KEY
```

If no API key is configured, RezoAI uses a limited local fallback and does not perform real model-driven optimization.

### Building From Source

This project is intended to be built from source. Build artifacts such as `bin/`, `build/`, Qt DLLs, and local IDE files should generally not be committed to the source repository.

Windows build prerequisites:

- Visual Studio with Desktop C++ tools
- Qt 5.15.2 MSVC 2019 64-bit kit
- CMake
- vcpkg

Example Windows Release build:

```powershell
cmd.exe /d /c 'call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 && cmake -S . -B build\msvc-release-qt5compat -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\5.15.2\msvc2019_64 -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake && cmake --build build\msvc-release-qt5compat --config Release'
```

Deploy Qt runtime files for local testing:

```powershell
& C:\Qt\5.15.2\msvc2019_64\bin\windeployqt.exe --release bin\rezonator.exe
```

Output executable:

```text
bin\rezonator.exe
```

See also:

```text
docs/build.md
```

### Repository Hygiene

Recommended to commit:

- `src/`
- `libs/` submodule references
- `help/`
- `img/`
- `docs/`
- `CMakeLists.txt`
- `README.md`
- `LICENSE`
- `vcpkg.json`
- `Schemas/` if you want to provide example `.rez` files

Recommended not to commit:

- `bin/`
- `build/`
- `.qtcreator/`
- `vcpkg_installed/`
- Generated DLLs
- Local settings
- API keys

### License

This project is distributed under the **GNU General Public License v3.0**. See `LICENSE`.

If you publish modified source code, keep the GPLv3 license and preserve upstream copyright/license notices.

---

## 中文

### 项目简介

这个仓库是 **reZonator** 的修改版。reZonator 是一个开源、跨平台的激光谐振腔设计与光束传播计算软件，可以用于高斯光束、光线矢量、谐振腔和单程光路系统分析。

这个版本新增了：

- 亮色 / 暗色主题切换：`View -> Dark Theme`
- Schema 参数滑动条编辑
- 参数调整时实时重新计算
- `Chat with RezoAI` 实验性 AI-provider 窗口，用于辅助搭建谐振腔和调参
- 受保护的 `Schemas/` 工作流：RezoAI 只会修改从仓库根目录 `Schemas` 文件夹打开的 `.rez` 文件

原始 reZonator 项目：

- 官网：http://rezonator.orion-project.org
- 上游仓库：https://github.com/orion-project/rezonator2

### RezoAI 使用方式

先把 `.rez` 文件放到仓库根目录的 `Schemas/` 文件夹，然后从软件里打开这个文件，再进入：

```text
Utils -> Chat with RezoAI
```

RezoAI 窗口会把当前光路上下文发送给兼容 OpenAI chat-completions 格式的 provider。上下文包括：

- 当前 `.rez` 文件路径
- Schema 类型
- 波长
- 元件和参数
- 稳定性状态
- 实时光斑半径计算结果

AI provider 需要返回结构化 JSON 动作。程序会验证这些动作，然后应用到当前内存中的 schema，并触发重新计算，使已经打开的 caustic、stability map 等图可以刷新。

当前支持的动作类型：

- `set_param`
- `add_element`
- `delete_element`
- `set_trip_type`
- `evaluate`

RezoAI 窗口中可以配置：

- Provider URL
- Model
- API Key

API Key 默认隐藏，可以通过 `Show / Hide` 按钮显示或隐藏。

也可以通过环境变量配置默认值：

```text
REZOAI_BASE_URL
REZOAI_MODEL
REZOAI_API_KEY
```

如果没有配置 API Key，RezoAI 只会使用有限的本地保底逻辑，不会进行真正的大模型自动优化。

### 从源码编译

这个仓库建议作为源码项目开源。`bin/`、`build/`、Qt DLL、本地 IDE 配置等构建产物一般不应该提交到源码仓库。

Windows 编译依赖：

- Visual Studio C++ 桌面开发工具
- Qt 5.15.2 MSVC 2019 64-bit
- CMake
- vcpkg

Windows Release 编译示例：

```powershell
cmd.exe /d /c 'call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 && cmake -S . -B build\msvc-release-qt5compat -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\5.15.2\msvc2019_64 -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake && cmake --build build\msvc-release-qt5compat --config Release'
```

本地运行前部署 Qt 运行库：

```powershell
& C:\Qt\5.15.2\msvc2019_64\bin\windeployqt.exe --release bin\rezonator.exe
```

编译后的可执行文件：

```text
bin\rezonator.exe
```

更多构建说明见：

```text
docs/build.md
```

### 开源提交建议

建议提交：

- `src/`
- `libs/` 子模块引用
- `help/`
- `img/`
- `docs/`
- `CMakeLists.txt`
- `README.md`
- `LICENSE`
- `vcpkg.json`
- `Schemas/`，如果你想提供示例 `.rez` 文件

建议不要提交：

- `bin/`
- `build/`
- `.qtcreator/`
- `vcpkg_installed/`
- 生成的 DLL
- 本地设置
- API Key

### 许可证

本项目使用 **GNU General Public License v3.0**。详见 `LICENSE`。

如果你发布修改后的源码，需要继续保留 GPLv3 许可证，并保留上游项目的版权和许可证声明。
