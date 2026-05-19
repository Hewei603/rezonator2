# ReZonator 全面优化可行性分析与升级规划

> 本文档基于对 rezonator2 源码仓库的实际分析生成，所有结论均附有文件路径或类名作为证据。
> 分析日期：2026-05-18。本轮未修改任何源码。

---

## 1. 项目现状总览

### 基本信息

| 项目 | 内容 |
|---|---|
| 项目名称 | reZonator (rezonator2) |
| 主要编程语言 | C++20 |
| GUI 框架 | Qt5/Qt6（Widgets 模块，支持 Help、PrintSupport、Svg） |
| 构建系统 | CMake（`CMakeLists.txt`，最低版本 3.16） |
| 应用入口 | `src/main.cpp` |
| 许可证 | GNU GPL v3（`LICENSE` 文件） |
| 是否允许修改/二次开发/分发 | 是，GPL v3 允许，但衍生作品须同样开源 |
| 版本管理 | `release/version.txt` 存储版本号，CMake 读取后注入编译宏 |

### 主要目录结构

```
rezonator2/
├── src/
│   ├── app/        # 应用层：设置、项目操作、消息总线
│   ├── core/       # 核心数据模型：元素、参数、Schema、Python/Lua API
│   ├── funcs/      # 功能窗口：Caustic、StabilityMap、BeamVariation 等
│   ├── io/         # IO 层：JSON 读写、INI 兼容读取
│   ├── math/       # 计算引擎：ABCD、Beam、RoundTrip、GaussCalculator 等
│   ├── widgets/    # UI 控件：参数编辑器、Schema 布局、图表辅助
│   ├── windows/    # 主窗口：ProjectWindow、SchemaViewWindow、AdjustmentWindow 等
│   ├── tools/      # 工具窗口：GaussCalculator、LensmakerWindow、IrisWindow 等
│   └── tests/      # 测试套件：30+ 测试文件
├── libs/
│   ├── orion/      # 内部工具库（MRU、MDI、样式表等）
│   └── custom-plot-lab/ # 自定义绘图库
├── docs/           # 文档
├── help/           # 帮助文件
├── calc/           # 暂未确认用途
└── tips/           # 提示文件
```

### 当前核心功能

- 谐振腔仿真：SW（驻波腔）、RR（环形腔）、SP（单程系统）三种模式
- ABCD 矩阵传播计算（`src/math/AbcdCalculator.h`）
- Gaussian beam caustic 计算（`src/math/CausticFunction.h`）
- 稳定区图（1D/2D Stability Map，`src/math/StabilityMapFunction.h`）
- 元件参数编辑（`src/windows/ElementPropsDialog.h`）
- 全局参数与公式系统（`src/core/Formula.h`，`src/core/Variable.h`）
- Python 脚本 API（嵌入式 Python，`src/core/PyRunner.h`，`src/core/PyModuleSchema.h`）
- Lua 脚本支持（`src/core/LuaHelper.h`）
- 自定义元件（公式定义矩阵，`src/core/ElementFormula.h`）
- 自定义函数（Python 代码，`src/app/CustomFuncsLib.h`）
- 参数调节工具（`src/windows/AdjustmentWindow.h`）
- JSON 格式项目文件（`.rez`，`src/io/SchemaWriterJson.h`）

### 当前软件定位

更像**科研工具**，兼具部分**工程工具**特征。有完整的物理模型和计算引擎，但缺少产品化工作流、材料库、自动优化和 AI 辅助。

### 脚本 API / 插件机制

- **已有**：嵌入式 Python API（`src/core/PyRunner.h`，`src/core/PyModuleSchema.h`，`src/core/PyModuleGlobal.h`）
  - `schema.elem()`、`schema.param()`、`schema.set_param()`、`schema.round_trip()` 等
  - 自定义 Python 函数窗口（`src/funcs/CustomPlotFuncWindow.h`，`src/funcs/CustomTableFuncWindow.h`）
- **已有**：Lua 脚本支持（`src/core/LuaHelper.h`）
- **已有**：自定义元件（公式定义矩阵，`src/core/ElementFormula.h`）
- **暂未确认**：是否有命令行 headless 模式或 REST API

### 测试体系

已有完整测试套件（`src/tests/`），包含 30+ 测试文件：
- `test_AbcdCalculator.cpp`、`test_BeamCalculator.cpp`、`test_RoundTripCalculator.cpp`（光学计算）
- `test_Schema.cpp`、`test_Element.cpp`、`test_Elements.cpp`（数据模型）
- `test_SchemaReaderJson.cpp`、`test_SchemaReaderIni.cpp`（IO 格式）
- `test_GaussCalculator.cpp`、`test_GrinCalculator.cpp`（专项计算）
- `test_Parameters.cpp`、`test_Values.cpp`、`test_Units.cpp`（参数系统）
- `test_Formula.cpp`、`test_LuaHelper.cpp`（脚本）
- GUI 测试：`test_ParamEditor.cpp`、`test_ParamsEditor.cpp`、`test_ElemSelectorWidget.cpp`

### 文档体系

- `docs/` 目录（暂未确认内容）
- `help/` 目录（Qt Help 格式）
- `README.md` 有功能说明和下载链接
- `Doxyfile` 存在，说明有 Doxygen 文档配置

---

## 2. 代码架构地图

### 2.1 GUI 层

**主窗口**
- 相关文件：`src/windows/ProjectWindow.h/.cpp`
- 相关类：`ProjectWindow : QMainWindow, SchemaToolWindow, IMessageBusListener`
- 职责：主 MDI 窗口，管理菜单栏、工具栏、Schema MDI 区域，监听 Schema 事件
- 潜在优化点：可添加 Command Palette、快捷键系统、状态栏增强

**Schema 视图窗口**
- 相关文件：`src/windows/SchemaViewWindow.h/.cpp`
- 相关类：`SchemaViewWindow`
- 职责：显示光学元件序列的图形化布局
- 潜在优化点：内联参数编辑、拖拽调整元件顺序

**元件属性编辑**
- 相关文件：`src/windows/ElementPropsDialog.h/.cpp`
- 相关类：`ElementPropsDialog`
- 职责：弹出对话框编辑单个元件参数
- 潜在优化点：改为侧边栏 Inspector，支持实时预览

**参数编辑控件**
- 相关文件：`src/widgets/ParamEditor.h/.cpp`，`src/widgets/ParamsEditor.h/.cpp`，`src/widgets/ValueEditor.h/.cpp`
- 职责：参数值输入控件，支持单位切换
- 潜在优化点：添加 slider/spinbox，支持鼠标滚轮调节

**Schema 元件表格**
- 相关文件：`src/widgets/SchemaElemsTable.h/.cpp`，`src/widgets/ElementsTable.h/.cpp`
- 职责：以表格形式显示元件列表
- 潜在优化点：内联编辑、快速参数调节

**Schema 图形布局**
- 相关文件：`src/widgets/SchemaLayout.h/.cpp`，`src/widgets/SchemaLayoutElems.h`，`src/widgets/SchemaLayoutLens.h` 等
- 职责：绘制光学元件的图形化表示
- 风险：改动可能影响渲染逻辑

**窗口通信机制**
- 相关文件：`src/app/MessageBus.h/.cpp`
- 相关类：`IMessageBusListener`
- 职责：全局消息总线，解耦窗口间通信
- 潜在优化点：可扩展为支持外部 AI Agent 订阅事件

**信号/槽/事件系统**
- 使用 Qt 标准信号槽机制
- `SchemaListener` 接口（`src/core/Schema.h`）提供细粒度事件：`elementChanged`、`schemaLoaded`、`recalcRequired` 等
- `ParameterListener` 接口（`src/core/Parameters.h`）监听参数变化

### 2.2 光学模型层

**元件基类与数据结构**
- 相关文件：`src/core/Element.h/.cpp`
- 相关类：`Element`（基类），通过 `DECLARE_ELEMENT` 宏定义派生类
- 职责：每个元件持有参数列表（`Z::Parameter`），维护 T/S 平面矩阵
- 元件种类（`src/core/Elements.h`）：
  - 空间：`ElemEmptyRange`、`ElemMediumRange`
  - 镜片：`ElemFlatMirror`、`ElemCurveMirror`、`ElemThinLens`、`ElemThickLens`
  - 柱面镜：`ElemCylinderLensT`、`ElemCylinderLensS`
  - 晶体/板：`ElemTiltedCrystal`、`ElemTiltedPlate`、`ElemBrewsterCrystal`、`ElemBrewsterPlate`、`ElemPlate`
  - 界面：`ElemNormalInterface`、`ElemBrewsterInterface`、`ElemTiltedInterface`、`ElemSphericalInterface`
  - 特殊：`ElemMatrix`（自定义 ABCD T&S）、`ElemMatrix1`（T=S）、`ElemPoint`
  - GRIN：`ElemGrinLens`、`ElemGrinMedium`
  - 热透镜：`ElemThermoLens`
  - 自定义公式元件：`ElemFormula`（`src/core/ElementFormula.h`）

**参数系统**
- 相关文件：`src/core/Parameters.h/.cpp`，`src/core/Values.h/.cpp`，`src/core/Units.h/.cpp`
- 相关类：`Z::ParameterBase`、`Z::Parameter`、`Z::ParameterListener`
- 职责：每个参数有 alias、label、name、description、单位维度（`Z::Dims`）、值（`Z::Value`）
- 已有：参数可见性控制（`visible()`），参数监听器
- 潜在优化点：缺少参数上下界约束、缺少参数表达式支持（如 `L = 2*f`）

**单位系统**
- 相关文件：`src/core/Units.h/.cpp`
- 相关类：`Z::Unit`、`Z::Dim`、`Z::Dims`
- 职责：支持线性（mm/cm/m）、角度（rad/deg/mrad）等维度，SI 单位转换
- 潜在优化点：暂未确认是否支持用户自定义单位

**Schema 模型**
- 相关文件：`src/core/Schema.h/.cpp`
- 相关类：`Schema`、`SchemaListener`
- 职责：持有元件列表、全局参数、泵浦参数、波长设置；通过 `SchemaListener` 广播事件
- Schema 类型：SP（单程）、SW（驻波腔）、RR（环形腔）
- 潜在优化点：缺少 schema diff、schema merge、版本历史

**项目保存与加载**
- 相关文件：`src/io/SchemaWriterJson.h/.cpp`，`src/io/SchemaReaderJson.h/.cpp`，`src/io/SchemaReaderIni.h/.cpp`
- 格式：`.rez` 文件（JSON 格式），兼容旧版 INI 格式读取
- 潜在优化点：缺少版本字段迁移机制，缺少 JSON schema 验证

### 2.3 计算引擎层

**ABCD 矩阵计算**
- 相关文件：`src/math/AbcdCalculator.h/.cpp`
- 相关类：`AbcdCalculator`
- 职责：从 round-trip 矩阵计算自洽光束参数（beam radius、front radius、half angle）

**Round-trip 计算**
- 相关文件：`src/math/RoundTripCalculator.h/.cpp`
- 相关类：`RoundTripCalculator`
- 职责：按 SW/RR/SP 模式组装 round-trip 矩阵序列，计算稳定性参数
- 支持：T/S 平面分离计算，splitRange 模式

**Gaussian beam 传播**
- 相关文件：`src/math/BeamCalculator.h/.cpp`，`src/math/GaussCalculator.h/.cpp`
- 职责：计算 Gaussian beam q 参数传播，waist 位置，beam radius

**Caustic 计算**
- 相关文件：`src/math/CausticFunction.h/.cpp`，`src/math/MultirangeCausticFunction.h/.cpp`，`src/math/MultibeamCausticFunction.h/.cpp`
- 职责：沿光路计算 beam radius 分布（caustic 曲线）

**稳定区计算**
- 相关文件：`src/math/StabilityMapFunction.h/.cpp`，`src/math/StabilityMap2DFunction.h/.cpp`
- 职责：扫描单参数或双参数，计算稳定性指标

**GRIN 计算**
- 相关文件：`src/math/GrinCalculator.h/.cpp`
- 职责：GRIN 介质的传播矩阵计算

**泵浦计算**
- 相关文件：`src/math/PumpCalculator.h/.cpp`，`src/core/Pump.h/.cpp`
- 职责：泵浦光束参数计算

### 2.4 数据持久化层

- 格式：JSON（`.rez`），通过 `SchemaWriterJson`/`SchemaReaderJson` 读写
- 兼容：旧版 INI 格式通过 `SchemaReaderIni` 读取
- 写入内容：general（波长、类型）、globalParams、paramLinks、formulas、windows、memos、elements、pumps
- 潜在优化点：缺少版本字段，缺少 JSON schema 验证，缺少 YAML/CSV 导出

### 2.5 可扩展性现状

- **已有 Python scripting API**：`PyModuleSchema`（`schema.*`）、`PyModuleGlobal`（`rezonator.*`）
  - 可读取元件、参数、波长，可设置参数，可计算 round-trip
  - 自定义 Python 函数窗口可生成 plot/table 输出
- **已有 Lua 脚本**：`LuaHelper`（暂未确认具体暴露的 API）
- **已有自定义元件**：通过公式定义矩阵（`ElementFormula`）
- **暂无**：REST API、WebSocket、MCP server、headless 模式、命令行批处理
- **暂无**：插件 SDK、外部程序控制接口

---

## 3. 当前软件的主要短板

### 3.1 用户体验短板

- **参数调节不够直观**：修改参数需要双击元件 → 打开对话框 → 找到参数 → 输入数值 → 确认。虽有 `AdjustmentWindow` 可逐步调节，但入口较深，不支持直接在 Schema 视图上拖动
- **缺少实时预览**：参数修改后需手动触发重算，无法在输入时即时看到 caustic 变化
- **缺少 slider/spinbox 调参**：`ParamEditor` 只有数值输入框，无滑动条
- **元件编辑入口较深**：需双击元件才能进入编辑对话框，不支持侧边栏 Inspector
- **图表交互有限**：基于 `custom-plot-lab`，暂未确认是否支持鼠标悬停显示数值、缩放等现代交互
- **缺少错误解释**：计算失败时提示不够友好，缺少物理原因说明
- **缺少新手引导**：无 guided workflow，新用户学习成本高
- **缺少模板库**：无常用腔型模板（V 型腔、Z 型腔、环形腔等）
- **缺少中文界面**：界面为英文，对国内用户有门槛

### 3.2 工程能力短板

- **GUI 与计算逻辑有一定耦合**：`funcs/` 目录下的窗口类直接持有计算函数对象，计算逻辑未完全独立为可单独调用的服务
- **缺少 CI/CD**：暂未确认是否有 GitHub Actions 或其他 CI 配置
- **文件格式扩展性有限**：`.rez` JSON 格式无版本字段，未来字段变更可能破坏兼容性
- **缺少日志系统**：`Protocol` 类（`src/core/Protocol.h`）提供了部分日志，但暂未确认是否有结构化日志
- **缺少性能 profiling**：`src/core/Perf.h` 存在，说明有性能测量基础，但暂未确认是否有完整 profiling 工具
- **缺少插件机制**：无标准插件 SDK，扩展只能通过修改源码或 Python 脚本

### 3.3 光学设计能力短板

- **缺少自动优化**：无参数优化引擎（梯度下降、遗传算法等）
- **缺少参数扫描 UI**：虽有 `StabilityMapFunction` 可扫描参数，但无通用参数扫描面板
- **缺少容差分析**：无 Monte Carlo 容差分析
- **缺少材料库**：无 Nd:YAG、LBO、BBO 等材料的折射率数据库
- **缺少非线性晶体库**：无 Sellmeier 方程、相位匹配计算
- **缺少 aperture clipping 警告**：无镜面光斑超出口径的自动警告
- **缺少 pump mode overlap 估算**：无泵浦模式与腔模重叠效率计算
- **缺少 M² 联动**：M² 因子对 caustic 的影响暂未确认是否完整支持

### 3.4 教学与可解释性短板

- **缺少物理解释**：计算结果只显示数值，无公式推导或物理意义说明
- **缺少 ABCD 矩阵分解视图**：无法直观看到每个元件对 round-trip 矩阵的贡献
- **缺少交互式教学模式**：无 step-by-step guided workflow

### 3.5 AI 化短板

- **已有 Python API，但无结构化 tool API**：现有 Python API 面向脚本编写者，不适合 LLM 直接调用
- **缺少 schema-to-text 表征**：无法将当前 schema 自动转为 LLM 可理解的文本描述
- **缺少 preview-before-apply 机制**：Python `set_param` 直接修改参数，无预览/确认步骤
- **缺少 action log**：AI 操作无审计日志
- **缺少仿真结果结构化导出**：plot data 无法直接导出为 JSON/CSV 供 AI 分析
- **缺少 RAG 文档库**：无光学设计知识库供 AI 检索

---

## 4. 全面优化方向清单

### 4.1 UI/UX 现代化

**优化项名称：** 参数 Inspector 侧边栏
目标：选中元件后在侧边栏实时显示并编辑参数，无需打开对话框
用户价值：减少操作步骤，提升调参效率
技术方案：在 `ProjectWindow` 添加可停靠 `QDockWidget`，监听 `SchemaListener::elementChanged`，动态加载 `ParamsEditor`
可能涉及的源码区域：`src/windows/ProjectWindow.h`，`src/widgets/ParamsEditor.h`，`src/core/Schema.h`
风险等级：低
实现难度：低
推荐优先级：P0
是否适合作为 MVP：是

---

**优化项名称：** 参数 Slider/Spinbox 调节
目标：在 Inspector 或 AdjustmentWindow 中为数值参数添加滑动条和步进框
用户价值：直观调参，实时看到 caustic 变化
技术方案：扩展 `ParamEditor`（`src/widgets/ParamEditor.h`），添加 `QSlider`/`QDoubleSpinBox`，绑定 `ParameterListener`
可能涉及的源码区域：`src/widgets/ParamEditor.h/.cpp`，`src/windows/AdjustmentWindow.h/.cpp`
风险等级：低
实现难度：低
推荐优先级：P0
是否适合作为 MVP：是

---

**优化项名称：** 鼠标滚轮细调参数
目标：在参数输入框上滚动鼠标滚轮可微调数值
用户价值：快速调参，无需键盘输入
技术方案：在 `ValueEditor`（`src/widgets/ValueEditor.h`）重写 `wheelEvent`，支持 Shift/Ctrl 粗细步进
可能涉及的源码区域：`src/widgets/ValueEditor.h/.cpp`
风险等级：低
实现难度：低
推荐优先级：P1
是否适合作为 MVP：否

---

**优化项名称：** 深色模式
目标：支持系统深色模式或手动切换
用户价值：减少眼疲劳，现代化外观
技术方案：扩展 `src/app/Appearance.h`，利用已有 `ORI_USE_STYLE_SHEETS` 机制切换 QSS 样式表
可能涉及的源码区域：`src/app/Appearance.h/.cpp`，`src/app.qss`
风险等级：低
实现难度：中
推荐优先级：P2
是否适合作为 MVP：否

---

**优化项名称：** Command Palette 命令面板
目标：Ctrl+P 快速搜索并执行任意功能（打开窗口、运行计算、添加元件等）
用户价值：提升高级用户效率，降低菜单层级
技术方案：新增 `CommandPaletteDialog`，注册所有 `QAction`，支持模糊搜索
可能涉及的源码区域：`src/windows/ProjectWindow.h`
风险等级：低
实现难度：中
推荐优先级：P2
是否适合作为 MVP：否

### 4.2 参数系统升级

**优化项名称：** 参数上下界约束
目标：为每个参数定义合法范围（如焦距 > 0，折射率 ≥ 1），输入越界时给出警告
用户价值：防止物理上不合法的参数值，减少调试时间
技术方案：在 `Z::ParameterBase`（`src/core/Parameters.h`）添加 `minValue`/`maxValue` 字段，在 `ParamEditor` 中校验
可能涉及的源码区域：`src/core/Parameters.h/.cpp`，`src/widgets/ParamEditor.h/.cpp`
风险等级：低
实现难度：低
推荐优先级：P1
是否适合作为 MVP：否

---

**优化项名称：** 参数表达式支持
目标：允许参数值输入表达式，如 `L = 2*f + 10`（mm）
用户价值：参数化设计，减少手动计算
技术方案：已有 `tinyexpr`（`src/math/tinyexpr.h`）和 `Formula`（`src/core/Formula.h`），可扩展 `ValueEditor` 支持表达式输入
可能涉及的源码区域：`src/widgets/ValueEditor.h/.cpp`，`src/core/Formula.h`，`src/math/tinyexpr.h`
风险等级：中
实现难度：中
推荐优先级：P2
是否适合作为 MVP：否

---

**优化项名称：** 参数扫描面板
目标：通用参数扫描 UI，选择任意参数、设置范围和步数，批量计算并显示结果
用户价值：快速探索设计空间，找到最优参数
技术方案：新增 `ParameterSweepWindow`，复用 `StabilityMapFunction` 的扫描逻辑，支持输出 caustic/stability 等指标
可能涉及的源码区域：`src/math/StabilityMapFunction.h`，`src/funcs/StabilityMapWindow.h`，新增窗口
风险等级：中
实现难度：中
推荐优先级：P1
是否适合作为 MVP：是（MVP C）

### 4.3 实时仿真与交互式设计

**优化项名称：** 参数变化后实时刷新 caustic
目标：修改参数后无需手动触发，caustic 图自动更新
用户价值：即时反馈，加速设计迭代
技术方案：在 `ParameterListener::parameterChanged` 回调中触发 debounce 定时器（100-200ms），后台线程重算，完成后更新 plot
可能涉及的源码区域：`src/core/Parameters.h`，`src/funcs/CausticWindow.h`，`src/math/CausticFunction.h`
风险等级：中（需注意线程安全）
实现难度：中
推荐优先级：P1
是否适合作为 MVP：是（MVP A）

---

**优化项名称：** Undo/Redo 系统
目标：支持撤销/重做参数修改和元件操作
用户价值：降低误操作风险，鼓励探索性调参
技术方案：基于 Qt `QUndoStack`，为 `set_param`、`elementChanged` 等操作封装 `QUndoCommand`
可能涉及的源码区域：`src/core/Schema.h`，`src/windows/ProjectWindow.h`，`src/core/Parameters.h`
风险等级：中
实现难度：高
推荐优先级：P2
是否适合作为 MVP：否

### 4.4 光学计算能力增强

**优化项名称：** 元件处 beam radius 自动表格
目标：一键生成所有元件处的 T/S beam radius 表格，标注 waist 位置
用户价值：快速评估镜面光斑大小，判断是否超出口径
技术方案：扩展 `BeamParamsAtElemsFunction`（`src/math/BeamParamsAtElemsFunction.h`），添加 waist 标注和口径警告
可能涉及的源码区域：`src/math/BeamParamsAtElemsFunction.h/.cpp`，`src/funcs/BeamParamsAtElemsWindow.h`
风险等级：低
实现难度：低
推荐优先级：P1
是否适合作为 MVP：是

---

**优化项名称：** Sensitivity / Tolerance 分析
目标：对每个参数计算其对稳定性/腰斑的灵敏度，输出灵敏度矩阵
用户价值：识别关键参数，指导公差设计
技术方案：新增 `SensitivityFunction`，对每个参数做小扰动，计算输出指标变化率
可能涉及的源码区域：`src/math/` 新增文件，`src/funcs/` 新增窗口
风险等级：低
实现难度：中
推荐优先级：P2
是否适合作为 MVP：否

### 4.5 非线性光学 / 倍频模块

ReZonator 适合做到的部分：
- **LBO/BBO/KTP 晶体作为光学元件**：已有 `ElemBrewsterCrystal`、`ElemTiltedCrystal`，可添加材料参数（折射率、长度）
- **晶体处 waist 优化**：通过参数扫描找到 LBO 处最优腰斑位置（Boyd-Kleinman 聚焦因子最大化）
- **walk-off 导致的像散估算**：基于晶体倾角和折射率，估算 T/S 平面 beam radius 差异
- **LBO 位置扫描**：扫描 LBO 在腔内位置，观察腰斑变化

应交给 SNLO 或专门模块的部分：
- 精确 Sellmeier 方程计算
- Type I/II 相位匹配角精确计算
- 温度接受带宽、光谱接受带宽
- 非线性转换效率精确计算（Boyd-Kleinman 积分）
- NCPM 温度精确估算

**优化项名称：** 非线性晶体材料库（简化版）
目标：内置 LBO/BBO/KTP 的基本参数（折射率、walk-off 角估算），供工程估算使用
用户价值：快速评估晶体放置方案，无需手动查文献
技术方案：新增 `MaterialDatabase` 类，存储常用晶体参数，在元件属性对话框中提供下拉选择
可能涉及的源码区域：新增 `src/core/MaterialDatabase.h`，`src/windows/ElementPropsDialog.h`
风险等级：低（只做工程估算，不做精确计算）
实现难度：中
推荐优先级：P2
是否适合作为 MVP：否

### 4.6 材料库与元件库

**优化项名称：** 常用腔型模板库
目标：内置 Linear、V 型、Z 型、Ring 等常用腔型模板，一键创建
用户价值：降低新用户入门门槛，加速原型设计
技术方案：在 `StartWindow`（`src/windows/StartWindow.h`）或新增 `TemplateDialog` 中提供模板选择，模板存储为 `.rez` JSON 文件
可能涉及的源码区域：`src/windows/StartWindow.h/.cpp`，`src/app/ProjectOperations.h`
风险等级：低
实现难度：低
推荐优先级：P1
是否适合作为 MVP：是

### 4.7 数据导出、报告与科研记录

**优化项名称：** Plot data CSV 导出
目标：将 caustic、stability map 等图表数据导出为 CSV 文件
用户价值：方便在 Python/Excel 中进一步分析
技术方案：在 `PlotFuncWindow`（`src/funcs/PlotFuncWindow.h`）添加"Export CSV"菜单项，调用 `FunctionGraph` 数据
可能涉及的源码区域：`src/funcs/PlotFuncWindow.h/.cpp`，`src/math/FunctionGraph.h`
风险等级：低
实现难度：低
推荐优先级：P0
是否适合作为 MVP：是

---

**优化项名称：** Schema JSON 导出（只读）
目标：将当前 schema 导出为格式化 JSON，供外部工具（AI、Python 脚本）读取
用户价值：打通 AI companion 的数据通道
技术方案：复用 `SchemaWriterJson`，添加"Export JSON"菜单项，输出到用户指定路径
可能涉及的源码区域：`src/io/SchemaWriterJson.h/.cpp`，`src/windows/ProjectWindow.h`
风险等级：低
实现难度：低
推荐优先级：P0
是否适合作为 MVP：是（MVP B）

---

**优化项名称：** Markdown 设计报告导出
目标：自动生成包含 schema 描述、参数表、caustic 图、稳定性结论的 Markdown 报告
用户价值：快速生成实验记录、汇报材料
技术方案：新增 `ReportGenerator` 类，遍历 schema 元件和计算结果，生成 Markdown 文本
可能涉及的源码区域：新增 `src/io/ReportGenerator.h`，`src/windows/ProjectWindow.h`
风险等级：低
实现难度：中
推荐优先级：P1
是否适合作为 MVP：是（Markdown 报告）

---

### 4.10 AI Agent / LLM 升级

#### AI Tool API 设计

**工具名：** `get_current_schema`
用途：获取当前 schema 的结构化描述（元件列表、参数、波长、类型）
输入 JSON：`{}`
输出 JSON：`{"type":"SW","wavelength_nm":1064,"elements":[{"label":"M1","type":"ElemCurveMirror","params":{"R":0.1}}]}`
是否只读：是 / 是否需要用户确认：否
物理校验规则：无 / 失败条件：schema 未加载

**工具名：** `set_element_parameter_preview`
用途：预览修改某元件参数后的效果（不实际应用）
输入 JSON：`{"element":"M1","param":"R","value":0.15}`
输出 JSON：`{"preview":{"stability_T":0.85,"stability_S":0.82,"waist_T_mm":0.12}}`
是否只读：是（预览模式） / 是否需要用户确认：否
物理校验规则：参数值在合法范围内 / 失败条件：元件不存在、值超出物理范围

**工具名：** `apply_parameter_change`
用途：实际应用参数修改
输入 JSON：`{"element":"M1","param":"R","value":0.15,"save_backup":true}`
输出 JSON：`{"success":true,"backup_id":"backup_20260518_001"}`
是否只读：否 / 是否需要用户确认：是
物理校验规则：参数值在合法范围内，修改后 schema 仍物理合法
失败条件：参数越界、schema 变为不稳定（可警告但不阻止）

**工具名：** `run_caustic_simulation`
用途：运行 caustic 计算，返回结构化数据
输入 JSON：`{"element":"M1","plane":"T"}`
输出 JSON：`{"positions_mm":[...],"beam_radius_mm":[...],"waist_mm":0.12,"waist_pos_mm":45.2}`
是否只读：是 / 是否需要用户确认：否
物理校验规则：schema 必须稳定 / 失败条件：schema 不稳定、无活跃元件

**工具名：** `export_plot_data`
用途：导出当前图表数据为 CSV
输入 JSON：`{"window":"caustic","format":"csv"}`
输出 JSON：`{"file_path":"/tmp/caustic_20260518.csv"}`
是否只读：是 / 是否需要用户确认：否
物理校验规则：无 / 失败条件：无活跃图表窗口

#### AI 架构路线比较

| 路线 | 优点 | 缺点 | 侵入程度 | 推荐度 |
|---|---|---|---|---|
| Native embedded AI panel | 深度集成，响应快 | C++ LLM SDK 复杂，维护成本高 | 高 | ★★☆☆☆ |
| External Python/FastAPI bridge | 利用已有 Python API，生态丰富 | 需暴露 HTTP 接口或文件交换 | 中 | ★★★★☆ |
| **MCP tool server（推荐）** | 标准化协议，可接入 Claude/GPT | 需实现 MCP server | 低 | ★★★★★ |
| File-based bridge（最低侵入） | 零侵入，只需 JSON 导出/导入 | 实时性差，无法实时预览 | 极低 | ★★★☆☆ |
| Scripting API wrapper | 利用已有 Python API | 安全边界模糊，需代码沙箱 | 低 | ★★★☆☆ |

推荐路线：先做 File-based bridge（MVP B），再升级为 MCP tool server（P3）。

### 4.11 Python / 脚本化 / API 化

**优化项名称：** 命令行 headless 模式
目标：支持 `rezonator --headless --schema input.rez --run caustic --output output.csv`
用户价值：批处理、CI 集成、Jupyter notebook 调用
技术方案：在 `src/main.cpp` 添加命令行参数解析，跳过 GUI 初始化，直接运行计算
可能涉及的源码区域：`src/main.cpp`，`src/app/ProjectOperations.h`，`src/math/CausticFunction.h`
风险等级：中 / 实现难度：高 / 推荐优先级：P2

**优化项名称：** MCP server（AI tool 接口）
目标：将 ReZonator 的计算能力暴露为 MCP tool server，供 Claude/GPT 等 LLM 调用
用户价值：AI Agent 可直接操作 ReZonator，无需人工中转
技术方案：用 Python 实现 MCP server，通过文件或 socket 与 ReZonator 通信；或利用已有 Python API 直接在 ReZonator 进程内运行 MCP server
可能涉及的源码区域：新增 `scripts/mcp_server.py`，`src/core/PyRunner.h`
风险等级：低（不侵入 C++ 核心） / 实现难度：中 / 推荐优先级：P3

### 4.12 测试与质量工程

**优化项名称：** 光学计算 golden tests
目标：为已知腔型（如标准 Fabry-Perot 腔）建立 golden test，验证计算结果不变
技术方案：在 `src/tests/` 添加 `test_GoldenCavities.cpp`，使用已知解析解验证
可能涉及的源码区域：`src/tests/`，`src/math/AbcdCalculator.h`
风险等级：低 / 实现难度：低 / 推荐优先级：P0

**优化项名称：** CI/CD 配置
目标：添加 GitHub Actions，自动构建和运行测试
技术方案：新增 `.github/workflows/build.yml`，配置 CMake 构建和测试运行
风险等级：低 / 实现难度：低 / 推荐优先级：P0

### 4.13 性能优化

- **plot refresh 性能**：caustic 重算应在后台线程执行，避免 UI 卡死；`CausticFunction` 计算完成后通过信号通知 `CausticWindow` 更新
- **matrix calculation cache**：对未变化的元件矩阵缓存结果，避免重复计算（`RoundTripCalculator` 中可添加 dirty flag）
- **sweep 并行化**：`StabilityMapFunction` 的参数扫描可用 `QThreadPool` 并行化
- **incremental recomputation**：只重算受参数变化影响的元件矩阵，而非全量重算

### 4.14 文件格式与互操作

- **`.rez` 格式版本化**：在 JSON 根节点添加 `"version"` 字段，支持迁移逻辑
- **JSON export（只读）**：已有 `SchemaWriterJson`，添加菜单项即可（P0）
- **CSV export**：plot data 导出为 CSV（见 4.7，P0）
- **SNLO 参数导出**：生成 SNLO 所需的晶体参数文本（波长、折射率、腰斑大小）（P2）
- **schema diff**：比较两个 `.rez` 文件的差异，输出 Markdown 格式报告（P3）

### 4.15 产品化与工程闭环

- **设计版本管理**：在项目内保存多个 schema 版本，支持对比（P3）
- **产品指标检查**：内置 checklist（镜面光斑 < 口径、稳定区宽度 > 阈值、像散 < 阈值）（P2）
- **实验数据回填**：允许用户输入实测 beam radius，与仿真对比（P3）
- **BOM / 元件清单**：自动生成元件采购清单（镜片规格、镀膜要求）（P3）

---

## 5. 推荐升级路线

### 5.1 P0：最小风险、最值得先做

目标：不改动核心计算逻辑，只做只读增强和工程基础设施
具体任务：
- T001：建立 build/run 文档（`docs/build.md` 补充 Windows 步骤）
- T002：Plot data CSV 导出（`PlotFuncWindow` 添加菜单项）
- T003：Schema JSON 只读导出（`ProjectWindow` 添加菜单项，复用 `SchemaWriterJson`）
- T004：光学计算 golden tests（`src/tests/test_GoldenCavities.cpp`）
- T005：CI/CD 配置（`.github/workflows/build.yml`）
涉及源码：`src/funcs/PlotFuncWindow.h`，`src/windows/ProjectWindow.h`，`src/io/SchemaWriterJson.h`，`src/tests/`
预期产物：CSV 导出功能、JSON 导出功能、CI 流水线
验证方式：手动测试导出文件格式，CI 绿灯
风险：极低
回滚方案：删除新增菜单项和测试文件，不影响任何已有功能

### 5.2 P1：短期可见成果

目标：提升日常使用体验，加速设计迭代
具体任务：
- T006：参数 Inspector 侧边栏（`QDockWidget` + `ParamsEditor`）
- T007：参数 Slider/Spinbox（扩展 `ParamEditor`）
- T008：实时刷新 caustic（debounce + 后台线程）
- T009：元件处 beam radius 自动表格增强（`BeamParamsAtElemsFunction` 添加 waist 标注）
- T010：常用腔型模板库（`.rez` 模板文件 + `StartWindow` 模板选择）
- T011：Markdown 设计报告导出（新增 `ReportGenerator`）
- T012：参数上下界约束（`Z::ParameterBase` 添加 min/max 字段）
涉及源码：`src/widgets/ParamEditor.h`，`src/windows/ProjectWindow.h`，`src/funcs/CausticWindow.h`，`src/math/BeamParamsAtElemsFunction.h`
预期产物：更流畅的调参体验，自动报告生成
验证方式：用户测试，caustic 实时更新延迟 < 200ms
风险：中（实时刷新需注意线程安全）
回滚方案：禁用实时刷新开关，恢复手动触发模式

### 5.3 P2：中期架构升级

目标：增强工程设计能力，打通 AI 数据通道
具体任务：
- T013：参数扫描面板（通用 `ParameterSweepWindow`）
- T014：Sensitivity 分析（新增 `SensitivityFunction`）
- T015：非线性晶体材料库（简化版，`MaterialDatabase`）
- T016：参数表达式支持（扩展 `ValueEditor` + `tinyexpr`）
- T017：Undo/Redo 系统（`QUndoStack`）
- T018：深色模式（扩展 `Appearance`）
- T019：SNLO 参数导出（新增导出菜单项）
- T020：产品指标检查 checklist（新增 `DesignCheckWindow`）
涉及源码：`src/math/`，`src/widgets/ValueEditor.h`，`src/app/Appearance.h`，`src/windows/`
预期产物：参数扫描工具、材料库、Undo/Redo
验证方式：参数扫描结果与手动计算对比，Undo/Redo 功能测试
风险：中（Undo/Redo 架构改动较大）
回滚方案：Undo/Redo 可作为独立功能开关，不影响已有操作流程

### 5.4 P3：长期平台化

目标：AI Agent 全流程，产品化 DPSS 设计平台
具体任务：
- T021：MCP tool server（`scripts/mcp_server.py`）
- T022：命令行 headless 模式（`src/main.cpp` 扩展）
- T023：设计版本管理（schema 版本历史）
- T024：实验数据回填与仿真对比
- T025：AI Agent 全流程（接入 Claude API，实现 preview-before-apply）
- T026：Companion web app（可选，基于 FastAPI + React）
涉及源码：`src/main.cpp`，新增 `scripts/`，`src/io/`
预期产物：可被 AI 调用的 MCP server，headless 批处理模式
验证方式：AI Agent 成功读取 schema 并生成设计建议，headless 模式输出正确 CSV
风险：高（AI 集成复杂，需严格安全边界）
回滚方案：MCP server 完全独立于 C++ 核心，可随时停用

---

## 6. 最小可行 MVP 建议

### MVP A：参数交互增强版

目标：先让 ReZonator 更好用，降低调参门槛
包含内容：
- 参数 Inspector 侧边栏（`QDockWidget` + `ParamsEditor`）
- Slider/Spinbox 调参（扩展 `ParamEditor`）
- 实时刷新 caustic（debounce + 后台线程）
- Plot data CSV 导出
- Undo/Redo（可选，难度较高）

开发难度：中
源码侵入程度：中（需修改 `ParamEditor`、`CausticWindow`、`ProjectWindow`）
展示效果：★★★★☆（调参体验明显提升）
对实验室项目价值：★★★★☆（加速腔型设计迭代）
对未来 AI Agent 价值：★★☆☆☆（为 AI 提供更好的参数控制基础）
推荐指数：★★★★☆

### MVP B：AI Companion 版（推荐首选）

目标：不深改 ReZonator，只通过文件/JSON 桥接，让 AI 能读懂当前 schema 并生成建议
包含内容：
- Schema JSON 只读导出（复用 `SchemaWriterJson`，添加菜单项）
- Plot data CSV 导出（`PlotFuncWindow` 添加菜单项）
- 外部 Python parser（解析 `.rez` JSON，生成 schema 文本描述）
- AI report generator（调用 Claude API，生成设计诊断报告）
- Parameter proposal（AI 建议参数，但不自动应用）

开发难度：低
源码侵入程度：极低（只添加两个菜单项，其余在 Python 脚本中实现）
展示效果：★★★★★（AI 能解释 schema，给出调参建议，生成报告）
对实验室项目价值：★★★★★（直接服务 Nd:YAG/LBO 设计流程）
对未来 AI Agent 价值：★★★★★（打通数据通道，为 MCP server 奠基）
推荐指数：★★★★★

### MVP C：光学优化版

目标：增强工程设计能力，支持参数扫描和自动优化
包含内容：
- 通用参数扫描面板（`ParameterSweepWindow`）
- 自动寻找最小腰斑位置（基于扫描）
- 自动减小 astigmatism（扫描 LBO 位置）
- 稳定区自动识别（扩展 `StabilityMapFunction`）
- 目标函数编辑器（简单版）

开发难度：高
源码侵入程度：中（需新增计算模块和 UI 窗口）
展示效果：★★★★☆（自动优化结果直观）
对实验室项目价值：★★★★☆（直接解决 LBO 位置优化问题）
对未来 AI Agent 价值：★★★☆☆（为 AI 提供优化工具）
推荐指数：★★★☆☆

**结论：推荐先做 MVP B，再做 MVP A，最后做 MVP C。**
MVP B 侵入最小、价值最高、最快出成果，且为后续 AI Agent 打通数据通道。

---

## 7. AI Agent 安全模型

如果未来要让 AI 操作 ReZonator，必须遵守以下安全约束：

### 7.1 操作权限分级

| 操作类型 | 权限级别 | 是否需要用户确认 |
|---|---|---|
| 读取 schema、参数、计算结果 | 只读 | 否 |
| 预览参数修改效果 | 只读预览 | 否 |
| 应用单个参数修改 | 写入 | 是 |
| 批量参数修改 | 写入 | 是（每次） |
| 删除元件 | 破坏性写入 | 是（强确认） |
| 保存文件 | 写入 | 是 |

### 7.2 必须实现的安全机制

- **read-only first**：AI 默认只能读取，写入操作需要显式授权
- **preview before apply**：所有参数修改先预览效果，用户确认后才应用
- **save copy before AI edits**：AI 修改前自动保存备份（`schema_backup_YYYYMMDD_HHMMSS.rez`）
- **undo/rollback**：AI 修改后可一键撤销，恢复到修改前状态
- **parameter bounds**：AI 不能设置超出物理合法范围的参数值（如负焦距、折射率 < 1）
- **unit validation**：AI 必须明确指定单位，不允许无单位的数值传入
- **physical validity check**：修改后自动检查 schema 是否仍物理合法（如腔长 > 0）
- **cavity stability check**：修改后自动计算稳定性，不稳定时给出警告（但不阻止）
- **wavelength consistency check**：检查所有元件的镀膜波长与当前波长是否兼容
- **action log**：所有 AI 操作记录到 `Protocol`（`src/core/Protocol.h`），包含时间戳、操作类型、参数变化
- **no hidden API key**：LLM API key 不能硬编码，必须从用户配置读取
- **provider abstraction**：支持切换不同 LLM provider（Claude、GPT、本地模型）
- **local/offline mode**：支持不联网的 mock provider，用于测试和离线使用
- **do not trust LLM hallucinated formulas**：AI 给出的光学公式必须经过 ReZonator 内部计算验证，不能直接使用 LLM 输出的数值
- **cite internal calculation source**：AI 给出的数值结论必须注明来源（来自 `AbcdCalculator`、`CausticFunction` 等）

### 7.3 禁止 AI 直接执行的操作

- 删除元件
- 修改 schema 类型（SW/RR/SP）
- 修改波长（可能影响所有计算）
- 保存文件（必须用户手动确认）
- 调用外部程序或网络请求（除 LLM API 外）

---

## 8. 与 Nd:YAG/LBO 561 nm 项目的结合

### 实验场景

- 808 nm 光纤耦合泵浦 Nd:YAG
- 目标基频：1123 nm（需抑制 1064 nm 竞争）
- LBO 腔内倍频到 561 nm
- 折叠腔（V 型或 Z 型）
- 关注点：1123 nm 起振、LBO 放置位置、腔模腰斑、像散、walk-off、光斑对称性、温控、长期稳定性

### ReZonator 升级后可以帮助解决的问题

| 问题 | ReZonator 能做什么 | 涉及功能 |
|---|---|---|
| 找 LBO 放置位置 | 扫描 LBO 在腔内位置，观察 LBO 处 waist 变化 | 参数扫描（P1） |
| 优化 LBO 处 waist | 自动寻找使 LBO 处 waist 最小的腔型参数 | 自动优化（P2） |
| 减小 sagittal/tangential 差异 | 扫描折叠镜角度，观察 T/S beam radius 差异 | 参数扫描（P1） |
| 评估 thermal lens 对稳定区影响 | 扫描 `ElemThermoLens` 焦距，观察稳定区变化 | 已有 StabilityMap |
| 扫描镜间距 | 扫描腔长参数，观察稳定性和 waist 变化 | 已有 StabilityMap |
| 生成调试报告 | 自动生成 Markdown 报告，包含 caustic 图和参数表 | Markdown 报告（P1） |
| 输出 SNLO 所需参数 | 导出 LBO 处 waist、波长、折射率等参数 | SNLO 导出（P2） |
| 生成产品化 checklist | 内置产品指标检查（镜面光斑、稳定区宽度、像散） | 产品指标检查（P2） |
| 对比不同 cavity design | 保存多个 schema 版本，对比 caustic 和稳定性 | 设计版本管理（P3） |

### ReZonator 不适合直接解决的问题

| 问题 | 原因 | 推荐工具 |
|---|---|---|
| 完整非线性转换效率精确计算 | 需要 Boyd-Kleinman 积分，超出 ABCD 矩阵范围 | SNLO |
| 精确温度相位匹配曲线 | 需要完整 Sellmeier 方程和温度依赖数据 | SNLO |
| 完整材料 Sellmeier 数据验证 | 需要权威材料数据库 | SNLO / 文献 |
| 实际噪声与长期稳定性测试 | 纯仿真无法预测实际噪声 | 实验测试 |
| 真实光斑 M² 测量 | 需要实际光束质量仪 | 实验测试 |

### 合理边界划分

```
ReZonator  →  resonator mode / cavity geometry / beam propagation
SNLO       →  nonlinear crystal / phase matching / conversion efficiency
实验测试   →  最终产品指标验证（功率、M²、噪声、稳定性）
AI Agent   →  连接以上流程，生成解释、建议、报告
```

### 具体工作流建议

1. 在 ReZonator 中建立 1123 nm 折叠腔模型（`ElemCurveMirror` × 2 + `ElemEmptyRange` × 3 + `ElemBrewsterCrystal`）
2. 扫描折叠镜角度，找到 T/S 像散最小的工作点
3. 在 LBO 位置放置 `ElemBrewsterCrystal`，扫描其位置，找到 waist 最优点
4. 添加 `ElemThermoLens` 模拟热透镜效应，扫描焦距，评估稳定区裕量
5. 导出 LBO 处 waist 大小和波长，输入 SNLO 计算倍频效率
6. 用 AI Companion 生成设计报告，包含上述所有步骤的结论和建议

---

## 9. 风险矩阵

| 风险 | 类型 | 严重程度 | 发生概率 | 影响 | 缓解策略 |
|---|---|---|---|---|---|
| GUI 与计算逻辑耦合，改动 UI 破坏计算 | 架构耦合风险 | 高 | 中 | 计算结果错误 | 先写 golden tests，再改 UI |
| 实时刷新引入线程竞争，导致崩溃 | GUI 改造风险 | 高 | 中 | 程序崩溃 | 使用 Qt 信号槽跨线程通信，禁止直接跨线程访问 Schema |
| ABCD 矩阵计算结果错误（重构引入 bug） | 计算结果错误风险 | 高 | 低 | 仿真结果不可信 | golden tests 覆盖所有元件类型 |
| LLM 幻觉给出错误光学公式或参数建议 | LLM 幻觉风险 | 高 | 高 | 用户误操作 | AI 建议必须经 ReZonator 内部计算验证，不直接使用 LLM 数值 |
| `.rez` 文件格式变更破坏旧文件兼容性 | 文件格式破坏风险 | 中 | 中 | 旧项目无法打开 | 添加版本字段，保留旧格式读取逻辑 |
| 参数扫描/优化计算量大，UI 卡死 | 性能风险 | 中 | 中 | 用户体验差 | 后台线程 + 进度条 + 取消按钮 |
| 用户误操作（AI 自动应用错误参数） | 用户误操作风险 | 高 | 中 | 设计被破坏 | preview-before-apply + save backup + undo |
| GPL v3 许可证限制商业分发 | 许可证风险 | 中 | 低 | 商业化受限 | 确认所有新增依赖的许可证兼容性 |
| 功能堆积导致维护成本失控 | 维护成本风险 | 中 | 高 | 代码质量下降 | 严格按优先级实施，每个功能有验收标准 |
| 过度工程化，偏离实际需求 | 过度工程化风险 | 中 | 中 | 浪费开发资源 | 每个 MVP 先验证用户价值，再扩展 |
| Python 嵌入版本与系统 Python 冲突 | 环境风险 | 中 | 中 | 脚本功能失效 | 固定 Python 版本，使用 vcpkg 管理依赖 |

---

## 10. 开发任务拆解

### P0 任务（立即可做，不改核心逻辑）

**T001：建立 build/run 文档**
目标：补充 Windows 构建步骤，确保新开发者能快速上手
输入：现有 `docs/build.md`，`CMakeLists.txt`，`vcpkg.json`
输出：更新后的 `docs/build.md`，包含 Windows/Linux/macOS 步骤
涉及文件：`docs/build.md`
验收标准：按文档步骤能成功构建并运行
是否允许改源码：否（只改文档）
风险：无

**T002：Plot data CSV 导出**
目标：在 caustic、stability map 等图表窗口添加"Export CSV"菜单项
输入：`PlotFuncWindow`，`FunctionGraph` 数据
输出：CSV 文件，包含 x/y 数据列
涉及文件：`src/funcs/PlotFuncWindow.h/.cpp`，`src/math/FunctionGraph.h`
验收标准：导出的 CSV 可在 Excel/Python 中正确读取
是否允许改源码：是（只添加菜单项和导出逻辑）
风险：低

**T003：Schema JSON 只读导出**
目标：在 File 菜单添加"Export JSON..."，导出当前 schema 为格式化 JSON
输入：`SchemaWriterJson`
输出：`.json` 文件，包含完整 schema 结构
涉及文件：`src/windows/ProjectWindow.h/.cpp`，`src/io/SchemaWriterJson.h`
验收标准：导出的 JSON 可被 Python 脚本解析，元件参数正确
是否允许改源码：是（只添加菜单项）
风险：低

**T004：光学计算 golden tests**
目标：为标准 Fabry-Perot 腔建立 golden test，验证 ABCD 计算结果
输入：已知解析解（平凹腔稳定条件，waist 公式）
输出：`src/tests/test_GoldenCavities.cpp`
涉及文件：`src/tests/`，`src/math/AbcdCalculator.h`，`src/math/RoundTripCalculator.h`
验收标准：测试通过，计算结果与解析解误差 < 0.1%
是否允许改源码：是（只添加测试文件）
风险：低

### P1 任务（短期可见成果）

**T005：参数 Inspector 侧边栏**
目标：在主窗口右侧添加可停靠 Inspector，选中元件后显示参数列表
输入：`ProjectWindow`，`ParamsEditor`，`SchemaListener`
输出：可停靠 `QDockWidget`，实时显示选中元件参数
涉及文件：`src/windows/ProjectWindow.h/.cpp`，`src/widgets/ParamsEditor.h`
验收标准：选中元件后 Inspector 立即更新，修改参数后 schema 正确更新
是否允许改源码：是
风险：中（需处理元件选中事件）

**T006：参数 Slider/Spinbox 调节**
目标：在 Inspector 中为数值参数添加滑动条和步进框
输入：`ParamEditor`，`Z::Parameter`
输出：扩展后的 `ParamEditor`，支持 slider 和 spinbox
涉及文件：`src/widgets/ParamEditor.h/.cpp`
验收标准：拖动 slider 时参数值实时更新，caustic 图实时刷新
是否允许改源码：是
风险：低

**T007：实时刷新 caustic**
目标：参数变化后 caustic 图自动更新（debounce 200ms）
输入：`ParameterListener`，`CausticFunction`，`CausticWindow`
输出：后台线程计算 + 信号通知更新
涉及文件：`src/funcs/CausticWindow.h/.cpp`，`src/math/CausticFunction.h`，`src/core/Parameters.h`
验收标准：参数修改后 200ms 内 caustic 图更新，UI 不卡死
是否允许改源码：是
风险：中（线程安全）

**T008：Markdown 设计报告导出**
目标：自动生成包含 schema 描述、参数表、稳定性结论的 Markdown 报告
输入：`Schema`，`RoundTripCalculator`，`CausticFunction`
输出：`src/io/ReportGenerator.h/.cpp`，菜单项
涉及文件：新增 `src/io/ReportGenerator.h/.cpp`，`src/windows/ProjectWindow.h`
验收标准：生成的 Markdown 文件包含所有元件参数和稳定性结论
是否允许改源码：是
风险：低

**T009：常用腔型模板库**
目标：在 StartWindow 提供 Linear/V 型/Z 型/Ring 腔模板
输入：预制 `.rez` 模板文件
输出：模板选择 UI，一键创建
涉及文件：`src/windows/StartWindow.h/.cpp`，新增 `templates/` 目录
验收标准：选择模板后创建正确的 schema，参数合理
是否允许改源码：是
风险：低

### P2 任务（中期架构升级）

**T010：参数扫描面板**
目标：通用参数扫描 UI，选择任意参数、设置范围和步数，批量计算
输入：`StabilityMapFunction` 扫描逻辑
输出：新增 `ParameterSweepWindow`
涉及文件：新增 `src/funcs/ParameterSweepWindow.h/.cpp`，`src/math/`
验收标准：扫描结果与手动逐点计算一致
是否允许改源码：是
风险：中

**T011：AI Companion（外部 Python 脚本）**
目标：外部 Python 脚本读取导出的 JSON，调用 Claude API，生成设计建议
输入：T003 导出的 JSON，T002 导出的 CSV
输出：`scripts/ai_companion.py`，生成 Markdown 报告
涉及文件：新增 `scripts/ai_companion.py`
验收标准：AI 能正确描述 schema，给出合理的调参建议
是否允许改源码：否（纯外部脚本）
风险：低（不侵入 C++ 核心）

---

## 11. 最终结论

### 这个项目是否值得改造？

**是，强烈值得。** ReZonator 已有坚实的计算引擎（ABCD 矩阵、Gaussian beam、稳定区计算）、完整的测试套件、嵌入式 Python API，以及 JSON 格式的项目文件。这些都是改造的良好基础。GPL v3 许可证允许修改和二次开发（衍生作品须同样开源）。

### 最适合先改哪里？

**先做 MVP B（AI Companion 版）**：
1. 在 `ProjectWindow` 添加"Export JSON"菜单项（复用 `SchemaWriterJson`，约 20 行代码）
2. 在 `PlotFuncWindow` 添加"Export CSV"菜单项（约 30 行代码）
3. 编写外部 Python 脚本 `scripts/ai_companion.py`，解析 JSON，调用 Claude API，生成设计报告

这三步合计约 1-2 天工作量，零风险，立即可用。

### 哪些想法应该暂缓？

- **Undo/Redo 系统**：架构改动大，风险高，暂缓到 P2
- **命令行 headless 模式**：需要大量重构，暂缓到 P2
- **MCP server**：依赖 MVP B 的数据通道，暂缓到 P3
- **非线性晶体精确计算**：超出 ABCD 矩阵范围，应交给 SNLO，不在 ReZonator 中实现
- **完整 AI Agent 自动操作**：安全边界复杂，暂缓到 P3

### 最推荐的 MVP 是哪个？

**MVP B（AI Companion 版）**，理由：
- 侵入程度极低（只添加两个菜单项）
- 价值最高（AI 能解释 schema，生成报告，直接服务实验室项目）
- 最快出成果（1-2 天可完成核心功能）
- 为后续 MCP server 打通数据通道

### 如果目标是做成 AI Agent 光学设计工具，应该先打通哪条链路？

```
ReZonator JSON 导出 → Python 解析器 → Claude API → 设计报告
```

具体步骤：
1. T003：Schema JSON 导出（P0，约 1 天）
2. T002：Plot data CSV 导出（P0，约 0.5 天）
3. T011：外部 Python AI Companion 脚本（P2，约 2-3 天）
4. 验证：用 Nd:YAG/LBO 1123 nm 腔型测试 AI 报告质量

### 下一步是否建议开始写代码？

**是，建议立即开始 T002 和 T003**（CSV 导出和 JSON 导出），这两个任务：
- 风险极低
- 不改动任何已有逻辑
- 立即为 AI Companion 提供数据通道
- 对用户也有独立价值（数据分析、外部工具集成）

### 开始写代码前还需要用户确认什么？

1. **构建环境确认**：当前 Windows 环境是否能成功构建 rezonator2？（需要 Qt、Python3、Lua、CMake）
2. **Claude API key**：是否有可用的 Claude API key 用于 AI Companion 脚本？
3. **MVP 优先级确认**：是否同意先做 MVP B（AI Companion），而非 MVP A（参数交互增强）？
4. **GPL 许可证确认**：改造后的版本是否计划开源？（GPL v3 要求）
5. **Python 版本确认**：系统 Python 版本是否与 ReZonator 嵌入的 Python 版本兼容？

---

*本文档基于 rezonator2 源码实际分析生成，分析日期：2026-05-18。本轮未修改任何源码。*

