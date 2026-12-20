# Qt 对比与未来开发计划

> opengui（`og`）核心能力对标 Qt，设计哲学上追求：无 MOC、纯 C++20、
> 弱侵入、可嵌入。本文整理 og 与 Qt 的 API 差异，并据此列出未来开发计划。

## 一、定位

- 命名空间：`og`
- 语言：C++20
- 三条铁律：无 MOC / 无裸指针所有权 / 无全局状态
- 现状：P0~P3 已完成（对象树、信号槽、事件循环、事件、绘制抽象、Flexbox、
  样式/主题、Button/Label/LineEdit/List/Table/Tree/Menu/MenuBar/ToolBar/Dialog）

## 二、API 映射表

| 功能 | Qt | opengui（`og`） |
|------|----|----|
| 对象树 | `QObject` + parent/child 裸指针 | `og::Object`，父用 `shared_ptr` 持子、子用 `weak_ptr` 观父 |
| 信号槽 | `signals:`/`slots:` 宏 + **MOC** | `og::Signal<Args...>` 成员，纯模板 |
| 连接/断开 | `QObject::connect` / `QMetaObject::Connection` | `Signal::connect` → `Connection` / `ScopedConnection` |
| 事件 | `QEvent` 家族 + `eventFilter` | `og::Event`（`accept`/`stopPropagation` 冒泡） |
| 事件循环 | `QCoreApplication::exec` / `QEventLoop` | `og::EventLoop`（`thread_local`） |
| 应用 | `QApplication` | `og::Application` |
| 顶层窗口 | `QWidget` / `QMainWindow` | `og::Window`（无头 + 原生双模式） |
| 控件基类 | `QWidget` | `og::Widget` |
| 基础控件 | `QPushButton`/`QLabel`/`QLineEdit` | `Button`/`Label`/`LineEdit` |
| 布局 | `QVBoxLayout`/`QHBoxLayout`/`QGridLayout` | `Box` + `FlexLayout`（只有 flexbox） |
| 列表/表格/树 | `QListView`/`QTableView`/`QTreeView` + Model | `ListView`/`TableView`/`TreeView`（数据直接持有） |
| 菜单 | `QMenuBar`+`QMenu`+`QAction` | `MenuBar`+`Menu`+`MenuItem` |
| 工具栏 | `QToolBar`+`QAction` | `ToolBar`+`addAction()` |
| 对话框 | `QDialog`（可 `exec()` 模态） | `Dialog`（非模态，`accepted`/`rejected`） |
| 绘制 | `QPainter`（路径/渐变/变换/字体整形） | `Painter`（矩形/椭圆/线/5×7 位图字体文本） |
| 样式 | QSS + `QStyle`/`QPalette` | `StyleSheet`（CSS 子集）+ `Theme` |
| 国际化 | `tr()` / `QTranslator` | 规划中（P4，gettext 兼容） |

## 三、关键差异

### 1. 信号槽：无 MOC（最大区别）
- Qt：`Q_OBJECT` + `signals:`/`slots:`，由 moc 生成元对象代码。
- og：声明成员 `Signal<> clicked;`，`clicked.connect(lambda)` /
  `clicked.connect(receiver, &Receiver::onClick)`，`clicked.emit()`。
  无代码生成器、编译期类型检查、接收者析构后自动跳过（`weak_ptr` guard）、
  `emit` 前快照（发射期间增删连接不影响本次发射）。

### 2. 所有权：无裸指针所有权
- Qt：`new QPushButton(parent)` 裸指针，靠 parent 析构递归 delete，需 `deleteLater()`。
- og：持有用 `shared_ptr`、观察用 `weak_ptr`，父对象用
  `vector<shared_ptr<Object>>` 托管子对象，跨 API 边界无裸 owning 指针。

### 3. 事件系统：更精简
- Qt：事件种类极多，支持 `installEventFilter`、`sendEvent`/`postEvent`。
- og：仅 `MouseEvent`/`KeyEvent`/`ResizeEvent`/`PaintEvent`/`CloseEvent`，
  `Widget::event()` 分发到 `onMousePress`/`onKeyPress` 等虚函数，未处理向父级冒泡。
  无 `eventFilter`、无 `postEvent`。

### 4. 布局：只有 Flexbox
- Qt：`QVBoxLayout`/`QHBoxLayout`/`QGridLayout`/`QFormLayout` + size policy。
- og：`FlexLayout`（direction / grow / shrink / basis / gap / justify / align），
  `Box` 在 resize 和 paint 前自动重排。无 Grid/Form、无 margin/padding。

### 5. 绘制能力差距明显
- Qt：`QPainterPath`、画笔/画刷、线性/径向渐变、旋转/缩放/剪切变换、抗锯齿，
  文本走 FreeType + 复杂文本整形。
- og：`fillRect/drawRect/fillEllipse/drawEllipse/drawLine/drawText` +
  `setClip/translate/save/restore`。无路径、无渐变、无旋转缩放，文本为内置
  5×7 位图字体、仅 ASCII。

### 6. 样式：CSS 子集 vs QSS
- Qt：QSS 较多选择器/属性 + `QStyle`/`QPalette` 平台原生风格。
- og：选择器仅类型/类/ID/状态伪类 + 后代/子代；`Style` 仅 5 个属性
  （背景色/文字色/边框色/边框宽/字号）；`Theme::light()/dark()` 挂在窗口树上。

### 7. 模型/视图：没有 Model/View 分离
- Qt：`QAbstractItemModel` + `QAbstractItemView` + `QModelIndex` + delegate。
- og：`ListView` 持 `vector<string>`、`TableView` 持二维 vector、`TreeView` 持
  `TreeItem` 树；数据内嵌，无 model/view 抽象与 delegate。

### 8. 线程/事件循环
- Qt：`QThread` + queued connection + `moveToThread` + `QTimer`。
- og：`thread_local` 的 `EventLoop::current()`，`post`/`postDelayed`/`addTimer`，
  跨线程投递 + `wakeUp()`；无 QThread 封装、无 queued 信号。

### 9. 控件丰富度与对话框
- Qt：`QComboBox`/`QSpinBox`/`QSlider`/`QCheckBox`/`QTabWidget`/`QScrollArea`/
  `QSplitter`/`QStatusBar`/`QMainWindow`/`QMessageBox`/`QFileDialog` 等。
- og：目前仅 Button/Label/LineEdit/Box/ToolBar/List/Table/Tree/Menu/MenuBar/Dialog；
  `Dialog` 非模态（`EventLoop` 单实例、不支持嵌套 `exec()`）。

### 10. 国际化 / 元对象
- Qt：`QMetaObject` 反射、`QVariant`、`Q_PROPERTY`、`tr()` + `QTranslator`。
- og：`typeName()` 仅用于样式选择器；无反射、无 QVariant、无属性系统；
  i18n（gettext 兼容）仍在规划。

## 四、未来开发计划

### P3.5 能力补强（紧接当前 P3，按优先级）

**绘制增强（高）**
- `Painter` 增加圆角矩形、`QPainterPath` 风格路径、线性/径向渐变、抗锯齿。
- 引入 FreeType 字体加载与渲染，替换 5×7 位图字体，支持非 ASCII 文本。
- 保留可替换后端，评估接入 Skia（GPU/CPU 双路径）。

**布局增强（高）**
- `FlexLayout` 增加 `padding`（四边）与 `margin`。
- 新增 `GridLayout`（行/列/跨格）。
- 引入最小/最大尺寸与 size policy。

**控件补全（高/中）**
- 复选框/单选按钮（`CheckBox`/`RadioButton`）、下拉框（`ComboBox`）、
  数值框（`SpinBox`）、滑块（`Slider`）、进度条（`ProgressBar`）。
- 滚动区（`ScrollArea`）、标签页（`TabWidget`）、分割器（`Splitter`）。
- `MainWindow` 等价物（菜单栏/工具栏/状态栏/停靠区），`StatusBar`。
- `MessageBox` / `FileDialog` / `ColorDialog` 常用对话框。

**模型/视图（中）**
- 抽象 `AbstractItemModel` + `AbstractItemView` + `ModelIndex`，把
  `ListView`/`TableView`/`TreeView` 改为基于模型，支持 delegate。

**模态与事件（中）**
- `EventLoop` 支持嵌套/局部循环，实现 `Dialog::exec()` 模态。
- 事件系统补强：`eventFilter`、`postEvent`、双击与滚轮事件。

### P4 国际化与平台
- `Translator`（gettext 兼容，上下文/复数/占位符）。
- HarfBuzz 复杂脚本整形 + ICU 双向文本（RTL）。
- 三平台 IME 接入（Windows/macOS/Linux）。
- 高分屏 DPI 自适应。
- 原生窗口/剪贴板/文件对话框抽象收尾。

### P5 稳定性与发布
- 公开 API 冻结（deprecation 流程）。
- 文档补全（Doxygen + 设计文档）。
- CI（Windows/macOS/Linux）+ ASan/UBSan + 截图回归。
- v1.0 发布。

### 质量门槛（贯穿所有阶段）
- 每个新控件过三关：单元测试 / 键盘可达性测试 / 截图基线（`og_screenshots`）。
- 三条铁律不变：无 MOC / 无裸指针所有权 / 无全局状态。
