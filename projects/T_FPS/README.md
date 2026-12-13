# UE5.8 C++ Multiplayer FPS 学习笔记
课程：UE5.8虚幻引擎C++多人FPS实战 
原课程：Stephen Ulibarri Unreal Engine 5.8 C++ Multiplayer First Person Shooter

> 本仓库仅存放学习笔记、代码片段，**不包含完整虚幻引擎工程资源**

## 环境要求
- Unreal Engine：5.8
- VS版本：vs2026
- C++标准：C++17

## 目录结构
- **`01-CourseNotes`**：按课程章节顺序，逐节学习记录
  跟着视频进度，记录每节课目标、新增代码、业务流程、区分 Server / Autonomous Client / Simulated Proxy
- **`02-ReusableKnowledge`**：通用可复用知识、面试重点汇总
  脱离课程时序，按技术领域整理，后续其他 UE 项目可以直接参考
- **`03-Troubleshooting`**：踩坑记录 + 问题排查手册
  包含现象、预期效果、根因、解决方案、预防方式，适合快速定位同类 bug
- **`assets/images`**：截图、示意图、Mermaid 配图

## 学习目标
1. 掌握 UE C++ 组件化开发、DataAsset 驱动配置
2. 理解多人游戏网络模型：服务器权威、RPC、Replicate、OnRep、客户端预测
3. 掌握 FPS 动画方案：AimOffset、TurnInPlace、OrientationWarping、FABRIK IK、AnimMontage
4. 实现第一人称双 Mesh 渲染方案（身体 + 手臂）
5. 完成武器、弹药、换弹、背包切换、伤害、死亡、计分、特殊击杀完整流程
6. 产出可用于求职展示的多人 FPS Demo
