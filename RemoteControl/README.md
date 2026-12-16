# RemoteControl — STM32F103C8T6 双侧四电机底盘固件

由 **STM32CubeMX 6.18.1** 生成，使用 **CMake + Ninja + arm-none-eabi-gcc（STM32CubeCLT）** 构建。

## 工具链

- STM32CubeCLT 1.22.0（含 arm-none-eabi-gcc、CMake、Ninja、ST-LINK GDB Server、STM32CubeProgrammer）
- 本机参考：`D:\tinyapp\STM32CubeCLT_1.22.0\...`

## 构建

```powershell
cd RemoteControl
cmake --preset Debug
cmake --build --preset Debug
```

产物：`build/Debug/RemoteControl.elf`。

## 接线

| 功能 | 引脚 | 外设/说明 |
| --- | --- | --- |
| 接收机 CH1（油门） | PA0 | TIM2_CH1，1µs 输入捕获 |
| 接收机 CH2（转向） | PA1 | TIM2_CH2，1µs 输入捕获 |
| 左侧 BTS7960 RPWM/LPWM | PA6/PA7 | TIM3_CH1/CH2，18kHz PWM |
| 右侧 BTS7960 RPWM/LPWM | PB0/PB1 | TIM3_CH3/CH4，18kHz PWM |
| 左侧编码器 A/B | PB6/PB7 | TIM4 编码器模式，4 倍频 |
| 右侧编码器 A/B | PA8/PA9 | TIM1 编码器模式，4 倍频 |
| 接收机/编码器 GND | GND | 与 STM32 共地；接收机 VCC 5V |
| BTS7960 R_EN/L_EN | 高电平 | 使能后才能转动 |

注意：
- 每侧两个 BTS7960 的 RPWM 并联到同一路 PWM、LPWM 并联到同一路 PWM；功率输出各自接对应电机。
- PA0~PA7 不是 5V 容忍引脚，接收机/编码器信号需为 3.3V 或加电平转换。
- BTS7960 的 12V 电机电源与 STM32 必须共地；5V 逻辑供电不要接到 12V。

## 模块结构

| 文件 | 作用 |
| --- | --- |
| `Core/Src/rc.c/.h` | 两路遥控 PWM 输入捕获与标准化（-1000~+1000） |
| `Core/Src/encoder.c/.h` | 左/右编码器测速（TIM4/TIM1） |
| `Core/Src/pid.c/.h` | 通用 PID/PI 算法（纯数学） |
| `Core/Src/motor_output.c/.h` | BTS7960 四路 PWM 输出 |
| `Core/Src/chassis.c/.h` | 差速混控 + 左右两侧 PI + 编码器故障保护 |
| `Core/Src/app_main.c/.h` | 初始化与 1ms/10ms 调度 |
| `Core/Inc/app_config.h` | 通道映射、机械参数、PID/保护参数 |

主要接口：
- `RC_GetValue(ch)` 返回 -1000~+1000；`RC_IsValid(ch)` 判断信号。
- `MotorOut_SetDuty(side, duty)`：正数开 RPWM，负数开 LPWM。
- `Chassis_SetCommand(throttle, steer)` 后由 `App_Loop()` 每 10ms 执行 `Chassis_Update()`。

## 控制逻辑

- RC CH1 = 油门，CH2 = 转向；左右混控：`左 = 油门 + 转向`，`右 = 油门 − 转向`。
- 编码器每 10ms 读一次计数差，单位 counts/10ms；左右各一个 PI，输出 PWM 0~±999。
- 编码器 PPR=11、减速比=169、4 倍频 → 7436 counts/输出轴一圈；最大转速按 100RPM 配置。
- 若某侧正转时编码器计数为负，修改 `app_config.h` 中对应的 `ENCODER_SIGN_LEFT/RIGHT`。
- 有目标但连续 500ms 无计数 → 该侧停机；遥控任一通道超过 100ms 无效 → 两侧停车并清 PI 积分。

## 烧录

```powershell
STM32_Programmer_CLI.exe -c port=SWD -w build\Debug\RemoteControl.elf -v -rst
```

或使用 CLion 的 ST-LINK 调试目标；烧录前先停止所有调试会话，避免 `ST-LINK_gdbserver.exe` 占用探针。

## 常见问题

| 现象 | 原因与处理 |
| --- | --- |
| 电机完全不转 | 确认 BTS7960 R_EN/L_EN 高电平、5V/12V 供电和共地；确认两路 RC 信号都有效（`RC_IsValid`）。 |
| 编码器读数为负 | 改 `app_config.h` 的 `ENCODER_SIGN_LEFT/RIGHT`；检查 A/B 接线。 |
| 转向相反 | 交换电机 M+/M- 或交换 `app_config.h` 里的 `RC_CH_THROTTLE/RC_CH_STEER` 映射。 |
| 编码器故障停机 | 检查编码器供电/AB 线；确认目标不为 0 时计数变化。 |
