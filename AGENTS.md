# AGENTS.md

给 AI 编码助手的项目上下文。先读本文件，再按需查看 `README.md` 与 `docs/`。

## 项目是什么

opengui（命名空间 `og`）是一个从零自研的现代 C++20 GUI 框架，核心能力对标 Qt，但无 MOC、无代码生成、弱侵入、可嵌入。当前为静态库（CMake target `og`，别名 `og::og`），原生后端仅 Windows（`src/platform/win32`），其他平台走 `src/platform/null`。

## 三条铁律（必须遵守）

1. **无 MOC**：信号槽/类型信息全部走模板（`og::Signal<Args...>`）与静态注册，不引入代码生成器。
2. **无裸指针所有权**：持有用 `std::shared_ptr`，观察用 `std::weak_ptr`；禁止用裸指针表达所有权。
3. **无全局状态**：禁止 `static` 可变对象；`EventLoop` 用 `thread_local`；`Theme` 附着在窗口树上。

## 构建与测试

```sh
cmake --preset dev -G Ninja   # 配置（preset 未指定生成器，需显式 -G Ninja）
cmake --build --preset dev    # 构建
ctest --preset dev            # 运行测试
```

- 工具链：MSYS2 MinGW-w64 g++（C++20），PATH 中可用；无 MSVC。
- 产物在 `build/dev/`：`libog.a`、`tests/og_tests.exe`、`tests/og_screenshots.exe`、`examples/<name>/og_<name>.exe`；`build/dev/compile_commands.json` 会导出。
- 示例支持 `--self-test`（无头运行，输出 `OK`/`FAIL`）；`og_screenshots.exe --update` 可更新 `tests/screenshots/*.ppm` 基线。
- `build/`、`.vscode/` 已在 `.gitignore` 中；仓库尚未 `git init`。

## 目录结构

- `include/og/`：公开头文件，全部 `#pragma once`，**禁止平台宏**（不得出现 `#ifdef _WIN32` 等）。
  - 核心：`object.hpp` `signal.hpp` `event.hpp` `event_loop.hpp` `widget.hpp` `window.hpp` `application.hpp`
  - 渲染：`render/`（`Painter`、`Image`、几何/颜色、`backends/software_painter`）
  - 控件：`widgets/basics`（Button/Label）、`containers`（Box/ToolBar）、`inputs`（LineEdit）、`views`（List/Table/Tree/Menu/MenuBar）、`dialogs`（Dialog）
  - 布局/样式：`layout/flex.hpp`、`style/`（property/selector/stylesheet）、`theme/theme.hpp`
  - 平台抽象：`platform/native_window.hpp`（实现放 `src/platform/<os>/`）
- `src/`：与 `include/` 镜像的实现；平台细节只在 `src/platform/win32/`、`src/platform/null/`。
- `examples/`：`hello_world` `counter` `native` `calculator` `layout` `theme` `input` `widgets` `studio`，每个都是独立可执行文件。
- `tests/unit/`：自带极简测试框架 `tiny_test.hpp` + `test_main.cpp`，每个模块一个 `*_test.cpp`。
- `tests/screenshots/`：无头渲染截图基线（`.ppm`）与 `screenshots.cpp`。
- `docs/`：`design/overview.md`（架构/规范）、`design/qt-comparison.md`、`adr/`（决策记录）；`docs/guides/` 暂无内容。

## 架构约束

分层自底向上：`core`（object/signal/event/event_loop）→ `rendering`（render/platform）→ `composition`（layout/style/theme）→ `widgets`。**底层不得依赖上层，反向依赖一律禁止。**

## 编码约定

- C++20，CMake 3.25+；编译选项 `-Wall -Wextra -Wpedantic`（MSVC 为 `/W4 /permissive-`），保持零警告。
- 命名：命名空间 `og::`；类/结构体大驼峰；成员函数小驼峰；字段小驼峰 + `_`；常量（`constexpr`）大驼峰；文件名小写下划线；头 `.hpp`、实现 `.cpp`。
- 头文件包含顺序：自身 → 标准库 → 第三方 → 其他 og 头（自底向上）。
- 无头测试用 `Window::show()`；真实 Win32 窗口用 `Window::showNative()`，事件循环与事件分发走同一套代码。
- 新增控件时同步在 `examples/` 与 `tests/unit/` 中覆盖；改绘制结果需同步 `tests/screenshots/` 基线。
- 注释只在“为什么”无法由代码本身表达时添加，默认不写。

## 当前状态

- 已完成：P0 骨架、P1 核心闭环、P2 Flexbox/样式表/主题、P3 控件补全（LineEdit/List/Table/Tree/Menu/ToolBar/Dialog，各有单元测试与截图基线）。
- 未完成：P4（`include/og/i18n/` 与对应 `src/i18n/` 目前为空，Translator/HarfBuzz/IME/RTL 待做；非 Windows 后端仅有 null 占位）、P5 稳定性与发布；`tools/` 下的 `ui_compiler`、`screenshot_diff` 目前为空目录。
- 注意：`plan.txt` 是早期立项规划原稿（含“P0”等旧状态），进度以 `README.md` 与本文件为准。

## 文档索引

- `README.md`：功能总览、构建命令、铁律、里程碑（首要入口）。
- `docs/design/overview.md`：分层架构、核心抽象表、头文件规范、测试策略、不做什么。
- `docs/design/qt-comparison.md`：与 Qt 的 API/设计对比。
- `docs/adr/0001-painter-abstraction.md`：Painter 后端可替换决策。
- `llms.txt`：给 LLM 的文档链接索引。
