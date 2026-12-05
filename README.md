# C++ Starter Project

一个基于 CMake 的 C++17 入门项目。当前程序会输出 `Hello, World!`，可作为后续
C++ 项目的起点。

## 环境要求

- CMake 3.16 或更高版本
- 支持 C++17 的编译器，如 GCC、Clang 或 MSVC
- Git

本项目没有第三方依赖。

## 构建和运行

克隆仓库并进入项目目录：

```bash
git clone https://github.com/madohhh/cpp.git
cd cpp
```

生成构建文件并编译：

```bash
cmake -S . -B build
cmake --build build
```

运行程序：

```bash
./build/main_app
```

Windows 使用 Visual Studio 等多配置生成器时，可以这样构建和运行：

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\main_app.exe
```

## 测试

项目包含一个 CTest 冒烟测试，用于确认程序能够运行并输出预期文本：

```bash
ctest --test-dir build --output-on-failure
```

如果使用多配置生成器，请指定配置：

```bash
ctest --test-dir build -C Release --output-on-failure
```

## 目录结构

```text
.
├── .github/
│   └── workflows/
│       └── cmake.yml       # GitHub Actions 构建与测试
├── .editorconfig           # 跨编辑器格式约定
├── .gitignore              # Git 忽略规则
├── CMakeLists.txt          # CMake 构建配置
├── README.md
└── src/
    └── main.cpp            # 程序入口
```

## 后续开发

- 新的头文件可以放入 `include/`，源文件可以放入 `src/`。
- 新增源文件后，需要在 `CMakeLists.txt` 中将其加入可执行目标。
- 提交前请确保本地构建和 CTest 测试通过。
- `build/`、编辑器配置和操作系统临时文件不会被提交。

## 持续集成

`.github/workflows/cmake.yml` 会在推送到 `main` 分支或发起 Pull Request 时，
在 Ubuntu、macOS 和 Windows 上执行构建与测试。
