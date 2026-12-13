# 课程时序笔记
> 跟随 Stephen Ulibarri UE5.8 Multiplayer FPS 课程顺序记录。
> 每一节独立新建 `xxx.md`，记录本节课学习内容。

## 子目录
- `01-Introduction`：课程开篇、项目初始化
- `02-CoreClasses`：基础核心类、角色搭建
- `03-Animation`：动画蓝图、AimOffset、Motion Matching、FABRIK IK
- `04-FiringWeapons`：射击逻辑、射线检测
- `05-Ammo`：弹药管理、客户端预测
- `06-CyclingWeapons`：武器切换
- `07-ReloadingWeapons`：换弹流程、蒙太奇、通知
- `08-Damage`：伤害、受击、生命值
- `09-SpecialEliminations`：特殊击杀、计分、游戏结束逻辑
- `10-BonusLecture`：附加拓展内容

## 单篇笔记模板
```markdown
# 标题

## 本节目标

## 新增类 / 组件 / 关键变量
- 类名：
  - 成员、UPROPERTY、复制标记、UFUNCTION

## 执行流程（标注运行端：[Server] / [Autonomous Client] / [Simulated Proxy]）
1.

## 引擎 API / 参数说明

## 设计取舍 & 要点

## 本节小坑（严重问题迁移至 03-Troubleshooting）
现象：
原因：
解决：
```
