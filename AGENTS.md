# AGENTS.md —— GS2475-8S5P BMS 软件 · AI 协作流水线总纲

> 依据《嵌入式BMS软件AI协作方法论 v1.0》(F:\ProjDoc\GS\2475\1.doc\逻辑框图\嵌入式BMS软件AI协作方法论.html) 建立。
> 核心目标：让 AI 每一次梳理/判断/结论都落盘成文件，下一次直接引用，不重新推导。

## 项目信息

- 项目名：GS2475-8S5P BMS 应用软件
- 源码根：`F:\ProjDoc\GS\2475\2.src\GS2475-8S5P-APP`
- MCU：N32L40X（国民技术，Cortex-M4）
- AFE：KC6310 / KC6313（蓝微电子。源码驱动文件名为 `kc61304h`，系沿用旧命名，实际芯片型号待代码地图阶段核实）
- 构建工具：Keil MDK（`Project/GS2475.uvprojx`）
- 客户：上海高仙（CANopen 协议，GB/T 27930 充电）
- Git：Gitea `803929/GS2475-8S5P-APP` + GitHub `maxuehan000/GS2475-8S5P-APP`，分支 `branch-GS2475-Single`

## 四阶段流水线

| 阶段 | 名称 | 输入 → 输出 |
|---|---|---|
| **0** | 资料入库 | 资料包 → 解密 → 消化 → `docs/knowledge/` 知识库 |
| 1 | 功能开发 | 知识库+代码地图 → 可编译代码+决策记录 |
| 2 | 调试细化 | 代码+抓包 → 修订代码+ADR |
| 3 | 静态检查 | 代码 → 检查报告 |
| 4 | 审查评分 | 全量改动 → 评分报告 → 回写问题台账 |

## 知识库目录（核心资产）

```
docs/knowledge/
├── 01_需求PRD/       # 客户需求、技术规格书消化
├── 02_硬件芯片/      # 每颗芯片一张「我们用到的」精简卡
├── 03_协议/          # CAN 帧格式、寄存器映射
├── 04_代码地图/      # 架构总览 + 模块卡片
├── 05_决策记录ADR/   # 每次改策略记一条
└── 06_测试审查/      # 检查报告、评分报告、问题台账
temp/plain/           # TSD 解密后的明文镜像（一次性产物，可丢弃）
```

## 当前进度（阶段 0 · 资料入库）

- [x] 建立知识库目录结构 + 本 AGENTS.md
- [x] 盘点资料完整性（见 `docs/knowledge/06_测试审查/资料盘点.md`）
- [x] 解密全部资料 → `temp/plain/`（见 `06_测试审查/解密产物清单.md`）
- [x] 逐份消化为精简 markdown → `01_需求` + `02_硬件` + `03_协议` 已建
  - `01_需求PRD/高仙GS2475技术规格书.md`（保护阈值表 + 电气参数 + 接插件）
  - `02_硬件芯片/KC6310_AFE芯片卡.md`（AFE 寄存器映射 + 管脚）
  - `03_协议/高仙CANopen通讯协议.md`（参数表 + 状态字定义）
- [x] 建立代码地图 → `04_代码地图`（架构总览 + 6 张模块卡片，覆盖全部 34 模块）
  - `04_代码地图/架构总览.md`（前后台时间片架构 + 主循环 + 数据流 + 全局数据）
  - `04_代码地图/模块卡片_BmsCtrl.md`（顶层调度中枢）
  - `04_代码地图/模块卡片_SocCalc.md`（SOC/SOH 估算）
  - `04_代码地图/模块卡片_AFE与ADC.md`（AFE驱动 + ADC采样）
  - `04_代码地图/模块卡片_保护逻辑.md`（charge/discharge/BatterCheck/Event）
  - `04_代码地图/模块卡片_CAN通讯.md`（CAN 通讯子系统）
  - `04_代码地图/模块卡片_辅助模块.md`（存储/电源/休眠/启动/外设/调试）
- [x] 更新 AGENTS.md 知识库指针

## 知识库指针（本阶段成果 → 后续阶段直接引用）

- 保护阈值需求：`01_需求PRD/高仙GS2475技术规格书.md`
- AFE 寄存器/管脚/通信：`02_硬件芯片/KC6310_AFE芯片卡.md`
- CAN 参数表/状态字：`03_协议/高仙CANopen通讯协议.md`
- 代码落点定位：`04_代码地图/架构总览.md` + 各模块卡片
- 待核实风险点：AFE 型号(kc61304h vs KC6310)、OCV修正未接入、Flash回读笔误

## 待消化（次要资料，按需再处理）

- 电芯 NTC / MOS NTC.pdf（热敏电阻阻值-温度表，SOC/温度采样时用）
- OTA升级方案.docx（升级流程，做 OTA 功能时用）
- 原理图 BMS-C.pdf（硬件连接核对，代码地图/调板时用）
- 逻辑框图.xmind（系统架构参考）

## 方法论五原则

1. 一次梳理，永久沉淀
2. 资料先消化后使用（密文/大手册先转精简 markdown）
3. 决策留痕（ADR）
4. 上下文预算（主 agent 只拿结论，探索交给子代理）
5. 诚实边界（高风险点人拍板）

## 关键环境事实

- TSD 解密白名单 EXE：`F:\Software\CodeBuddy CN\CodeBuddy CN.exe`（`ELECTRON_RUN_AS_NODE=1` 以 Node 模式运行）
- venv Python：`C:\Users\803929\.workbuddy\binaries\python\envs\default\Scripts\python.exe`
- Node：`C:\Users\803929\.workbuddy\binaries\node\versions\22.23.4-6`
- 解密技能：`C:\Users\803929\.workbuddy\skills\BW-TSD-Extract\`
