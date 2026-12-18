# 板球系统 动力学 3D 仿真 (MATLAB)

`ball_plate_3d_sim.m` 是一个**自包含**的 MATLAB 脚本，实现板球（Ball-on-Plate）系统的
动力学 3D 可视化仿真。不涉及机械结构 CAD，只做"平板倾斜 + 小球滚动"的动力学效果演示。

## 物理与控制模型
- 实心均质小球，纯滚动：有效质量 `m_eff = 7m/5`，即加速度增益 `K = 5g/7 ≈ 7.01 (m/s²)/rad`
- 动力学：`ax = K·sin(θy) − b·vx`，`ay = K·cos(θy)·sin(θx) − b·vy`
- 控制：串级 PID（位置环 P → 速度环 PI），两轴独立，平板倾角限幅 ±12°
- 平板 600×600mm，9 个目标圆 Ø40mm、间距 250mm，小球 Ø20mm（与赛题一致）

## 运行方式
1. **交互看动画**：在 MATLAB 中打开本目录，`F5` 运行 `ball_plate_3d_sim.m`。
   左侧为 3D 场景（平板随倾角旋转、小球滚动），右上为 2D 顶视轨迹，右下为误差/倾角曲线。
2. **批处理生成预览**（生成 `preview.png`、`preview_center.png`、`preview.gif`）：
   ```matlab
   matlab -batch "cd('D:\STM32CubeIDE\STM32CubeIDE Project\Ball_Plate\sim'); SAVE_PREVIEW=true; ball_plate_3d_sim"
   ```

## 演示流程（总时长 27s）
| 时间段 | 动作 |
|---|---|
| 0–6s | 小球从目标 1 处出发 → 中心目标 5 |
| 6–11s | 中心 → 目标 1 |
| 11–21s | 目标 1 → 目标 9；t=16.5s 施加一次速度冲击，演示抗扰动恢复 |
| 21–27s | 目标 9 → 中心目标 5，稳定停留 |

实测各目标点稳态误差 < 1mm，远小于目标圆半径 20mm，且全程小球未出界。

## 主要可调参数（脚本顶部"参数区"）
- `Kp_pos` / `Kp_vel` / `Ki_vel`：串级 PID 增益（调大响应更快，过大可能振荡）
- `theta_max`：倾角限幅（默认 12°）
- `b_damp`：等效滚动阻尼
- `coords`：9 个目标圆坐标
- `tvec` / 调度段：目标切换时序
- `gif_every`：GIF 抽帧间隔

## 文件说明
- `ball_plate_3d_sim.m`：仿真主脚本
- `preview.png`：t≈13s 的运动中快照（平板明显倾斜）
- `preview_center.png`：t≈25s 的终态快照（球稳定在中心）
- `preview.gif`：完整过程动画（半分辨率以减小体积）
