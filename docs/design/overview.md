# opengui 设计总览

版本：v0.1 · 状态：P0–P3 已完成（核心闭环、布局/样式/主题、控件补全）；P4 国际化与平台待开发

## 1. 定位

`og` 是一个从零自研的现代 C++ GUI 库，核心能力对标 Qt，设计哲学上追求：

- **无 MOC**：全部信号槽 / 类型信息走模板与静态注册。
- **纯 C++20**：不依赖任何代码生成器，头文件仅静态分发。
- **弱侵入 / 可嵌入**：不要求继承沉重的基类体系，可裁剪、体积可控。

## 2. 分层架构

```
widgets/        控件层：basics / containers / inputs / views / dialogs
composition     组合层：style / i18n / layout / theme
rendering       渲染层：render (Painter/Font/TextShaper) + platform
core            核心层：object / signal / event / event_loop
```

依赖方向：**底层不依赖上层；上层可依赖下层。反向依赖一律禁止。**

## 3. 核心抽象

| 抽象 | 职责 |
|------|------|
| `Object` | 对象树 + 生命周期标志 `alive_`；父持子 `shared_ptr`，子观父 `weak_ptr` |
| `Signal<T...>` | 模板信号；`emit` 前快照 + 接收者 guard 过滤 |
| `Event` | 事件基类，`accept` / `ignore` + `stopPropagation` 双态 |
| `EventLoop` | `post` / `postDelayed` / 定时器 / 跨线程投递；`thread_local` 提供 |
| `Widget` | 继承 `Object`，几何 + 绘制入口 + 事件处理 + 样式挂点 |
| `Window` | 顶层窗口，绑定原生窗口后端 / 软件后端 |
| `Painter` | 2D 绘制接口，后端可替换（软件 / Skia） |
| `Translator` | gettext 兼容翻译，上下文 + 复数 |
| `StyleSheet` | CSS 子集：属性系统 + 选择器 + 级联 |

## 4. 三条铁律

1. **无 MOC**：不引入代码生成器（`.ui` 编译器除外）。
2. **无裸指针所有权**：持有 `shared_ptr`、观察 `weak_ptr`。
3. **无全局状态**：禁止 `static` 可变对象；`EventLoop` 走 `thread_local`；
   Theme 附着在窗口树上。

## 5. 头文件规范

- 全部 `#pragma once`。
- 禁止平台宏（`#ifdef _WIN32` / `__APPLE__`），平台差异只在 `src/platform/<os>/`。
- 包含顺序：自身 → 标准库 → 第三方 → og 其他（自底向上）。
- 命名：命名空间 `og::`；类/结构大驼峰；成员函数小驼峰；字段小驼峰 + `_`；
  常量大驼峰；文件名全小写下划线；头 `.hpp`、实现 `.cpp`。

## 6. 测试策略

- 单元测试：对象树 / 信号槽 / 事件分发 / 布局计算 / 选择器解析。
- 集成测试：跨模块（Widget + Layout + Style）。
- 截图对比：控件四态（默认 / hover / press / disabled）PNG 基线。
- 内存与资源：Linux ASan/UBSan；Windows Application Verifier。

## 7. 边界（不做什么）

WebView（CEF/WebView2/WebKitGTK）、富文本（走 WebView）、PDF（PDFium）、
视频（FFmpeg）、3D（独立插件）、高级图表（ImPlot）均**不自研**，走成熟库接入。
同时不做拖拽式设计器、移动端原生 UI 抽象、浏览器内核、脚本语言绑定（首版）。

## 8. 相关文档

- 决策记录：`docs/adr/`
- 阶段复盘：`docs/guides/retro-*.md`
