# RemoteControl — STM32F103C8T6 遥控接收固件

由 **STM32CubeMX 6.18.1** 生成，使用 **CMake + Ninja + arm-none-eabi-gcc（STM32CubeCLT）** 构建，可直接用 CLion 2026.2 打开本目录。

## 工具链

- STM32CubeCLT 1.22.0（含 arm-none-eabi-gcc、CMake、Ninja、ST-LINK GDB Server、STM32CubeProgrammer）
- 构建要求 `arm-none-eabi-gcc` 在 `PATH` 中。本机参考：
  - `D:\tinyapp\STM32CubeCLT_1.22.0\GNU-tools-for-STM32\bin`
  - `D:\tinyapp\STM32CubeCLT_1.22.0\CMake\bin`
  - `D:\tinyapp\STM32CubeCLT_1.22.0\Ninja\bin`

## 构建

```powershell
cd electrical/RemoteControl
cmake --preset Debug
cmake --build --preset Debug
```

产物：`build/Debug/RemoteControl.elf`（`build/` 已被 `.gitignore` 忽略）。

## 烧录

### 方法一：STM32CubeProgrammer 命令行（推荐，已验证）

```powershell
STM32_Programmer_CLI.exe -c port=SWD -w electrical\RemoteControl\build\Debug\RemoteControl.elf -v -rst
```

`-v` 下载后校验，`-rst` 复位并运行。成功时输出 `Download verified successfully` 与 `MCU Reset`。

### 方法二：CLion（内置 STM32 支持）

1. CLion **只打开 `electrical/RemoteControl`**（`CMakeLists.txt` 所在目录），不要打开父目录 `electrical`。
2. 等 CMake 加载完成，构建配置选择 `Debug-STM32`，先 Build。
3. 使用 ST-LINK 调试目标下载/调试（CLion 会自动注入名为 `ST-LINK` 的调试配置，GDB Server 与 CubeProgrammer 路径可在其设置中确认）。
4. **烧录前先停止所有调试会话**，确保任务管理器中不存在残留的 `ST-LINK_gdbserver.exe`。

### 方法三：STM32CubeProgrammer 图形界面

连接 SWD → 打开 `build/Debug/RemoteControl.elf` → Download → 勾选 Run after programming。

## 遥控解包与电机闭环控制（已实现）

HOTRC DS600 标配 F-06A 接收机是 **6 路独立 PWM，每路一根信号线**；当前解包 CH1（PA0/TIM2 PWM Input）。

### 接线

| 功能 | STM32 引脚 | 外设 / 外部模块 |
| --- | --- | --- |
| 接收机 CH1 信号 | PA0（板载 A0） | TIM2_CH1，PWM Input，1µs 计数 |
| 接收机 GND / VCC | GND / 5V | F-06A 供电 4~14V |
| BTS7960 RPWM（正转） | PA6 | TIM3_CH1，PWM 18kHz，0~999 |
| BTS7960 LPWM（反转） | PA7 | TIM3_CH2，PWM 18kHz，0~999 |
| 编码器 A | PB6 | TIM4_CH1，编码器模式 |
| 编码器 B | PB7 | TIM4_CH2，编码器模式 |
| 编码器 VCC / GND | 建议 3.3V / GND | 与 STM32 共地 |
| BTS7960 R_EN / L_EN | 高电平 | 接 5V/3.3V，必须使能才能转动 |
| BTS7960 VCC / GND | 5V / GND | 电机 12V 电源与 STM32 必须共地（不要接 3.3V） |

### CubeMX 配置

- **TIM3**：CH1（PA6）PWM Generation CH1、CH2（PA7）PWM Generation CH2；Prescaler = 3、Counter Period = 999 → 18kHz；两路 Pulse 初始为 0。
- **TIM2**：保持原样（PA0 PWM Input，1µs）。
- **TIM4（编码器）**：代码 `motor.c` 中已经直接初始化 TIM4 编码器模式（PB6/PB7，PSC=0，ARR=65535，TI1+TI2 四倍频），所以**不需要**在 CubeMX 里再配 TIM4；若你更想在 CubeMX 里配置，选 TIM4 → Combined Channels → Encoder Mode（TI1 and TI2），PSC=0、ARR=65535，PB6/PB7，生成代码后用 `HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL)` 替换 `motor.c` 里的手动初始化。
- **PB0 不再使用**：原来 PB0 的 TIM3_CH3/CH4 单路 PWM 输入只能测单相信号，无法判断 AB 编码器方向；已去掉。
- **LED 已删除**：`led.c/led.h` 删除，PA6 改作 BTS7960 的 RPWM。

### 控制逻辑

- RC CH1 脉宽：`1000µs = 反向满速`，`1500µs = 停止`，`2000µs = 正向满速`（固定映射，可在 `rc.h` 改 `RC_PULSE_MIN_US/MAX_US/CENTER_US`）。
- TIM4 每 10ms 读取编码器计数差值，得到带符号的实测速度（counts/10ms）。
- PI 控制器：误差 = 目标速度 − 实测速度，输出 = Kp×误差 + Ki×积分/16，限幅到 ±999，写入 RPWM/LPWM；正转只开 RPWM，反转只开 LPWM。
- 遥控信号超过 100ms 无效时立即停止并清零积分（失效保护）。
- 机械参数在 `motor.h`：编码器 PPR=11、减速比=169、四倍频 → 7436 counts/输出轴一圈；最大转速按 100RPM 计算（请按实物编码器线数/电机转速修正）。PI 参数 `MOTOR_KP=8`、`MOTOR_KI=1`，先调 Kp 再加 Ki。
- 若电机正转时编码器读数为负，把 `motor.h` 里的 `MOTOR_ENCODER_SIGN` 改成 `-1`。
- 调试 API：`Motor_GetTarget()`、`Motor_GetSpeed()`、`Motor_GetPosition()`、`Motor_Stop()`。

## 常见问题

| 现象 | 原因与处理 |
| --- | --- |
| `ST-LINK error (DEV_CONNECT_ERR)` / 探针固件版本为空 | ST-Link 被占用。停止 CLion 调试，结束任务管理器中的 `ST-LINK_gdbserver.exe` 后重试；同一时间只能有一个工具占用探针。 |
| 电机完全不转 | 先确认 BTS7960 的 R_EN/L_EN 已接高电平、5V 逻辑供电和 12V 电机供电正常且与 STM32 共地；再用 SWD 读 `Motor_GetTarget()`/`Motor_GetSpeed()` 看是否有目标与编码器计数。 |
| 电机转但编码器读数为负 | 把 `motor.h` 中 `MOTOR_ENCODER_SIGN` 改为 `-1`；仍不对则检查 PB6/PB7 的 A/B 接线。 |
| 转向反了 | 交换电机 M+/M- 两根线，或交换 `TIM3_CH1`/`TIM3_CH2` 的输出引脚配置。 |
| CLion 代码提示/索引异常 | `File → Reload CMake Project`；不要保留旧的 `cmake-build-*` 目录；确认选中的是 `Debug-STM32` 配置。 |
| 换电脑后构建失败 | 安装 STM32CubeCLT 并把 `GNU-tools-for-STM32\bin`、`CMake\bin`、`Ninja\bin` 加入 `PATH`，或使用 CLion 自动检测的 STM32 工具链。 |

## 当前状态

- MCU：STM32F103C8T6（中容量，64KB Flash / 20KB RAM）
- 时钟：HSE 8MHz × PLL9 = 72MHz
- 已生成 GPIO / RCC / SysTick / TIM2 / TIM3 初始化
- 已实现 DS600 CH1 PWM 解包 + BTS7960 单电机速度闭环（PI、双方向、100ms 信号丢失保护）
- 待添加：CH2~CH6 解包、串口调试、舵机控制
