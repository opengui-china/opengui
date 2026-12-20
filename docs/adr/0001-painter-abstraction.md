# ADR-0001: Painter 后端抽象

- 日期：2025
- 状态：已接受

## 上下文

规划书 §十 风险 R5 指出 Skia 依赖过重会拖累包体积与构建时间。若 `Widget`
直接依赖 Skia，用户包含 `widget.hpp` 就会把 Skia 拖进编译单元，违反质量目标
“编译期依赖尽量小”。

## 决策

引入后端可替换的 `og::Painter` 抽象接口（`include/og/render/painter.hpp`），
具体后端放在 `include/og/render/backends/` 下：

- 首版提供 `SoftwarePainter`：纯 CPU 光栅化到 `Image`，无第三方依赖。
- Skia 后端后续落在 `render/backends/skia`，且仅在 `src` 中引用，不泄漏到
  `widget.hpp`。

`Painter` 接口暴露最小原语（fill/draw rect/ellipse/line/text、clip、
translate、save/restore），足够支撑控件绘制与截图基线。

## 后果

- 优点：软件后端可回退；头文件零 Skia 依赖；截图测试可无头运行。
- 代价：文本排版在软件后端仅提供 Latin-only 位图字形，真正的 FreeType /
  HarfBuzz 在 P4 接入。
