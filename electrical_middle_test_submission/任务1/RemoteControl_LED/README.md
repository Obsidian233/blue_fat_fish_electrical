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

## 遥控解包与 LED 调光（已实现）

HOTRC DS600 标配 F-06A 接收机是 **6 路独立 PWM，每路一根信号线**；当前解包 CH1：

| 信号 | STM32 引脚 | 外设配置 |
| --- | --- | --- |
| 接收机 CH1 信号 | PA0（板载 A0） | TIM2_CH1，PWM Input 模式，1µs 计数 |
| 接收机 GND | GND | 必须与开发板共地 |
| 接收机 VCC | 5V | F-06A 供电 4~14V |
| LED（串限流电阻） | PA6 | TIM3_CH1，1kHz PWM 调光 |

- 亮度映射是**固定范围**，在 `rc.h` 中定义：
  - `RC_PULSE_MIN_US = 1380` → 亮度 0%
  - `RC_PULSE_MAX_US = 1440` → 亮度 100%
  - 中间按线性比例变化；无校准、无滤波、上电立即生效。
  - 这两个值来自实测 CH1 微调行程（只有几十 µs）。换成其他通道/遥控器或改微调范围时，只改 `rc.h` 这两个宏即可。
- 同时兼容 50Hz（模拟舵机模式）和 330Hz（数字舵机模式）。实测当前接收机为 **330Hz、CH1 中位 1500µs**。
- 超过 **100ms** 收不到有效帧（接收机断电/失控）判定信号丢失，LED 熄灭（失效保护）。
- 代码：`Core/Src/rc.c`、`Core/Inc/rc.h`（解包）、`Core/Src/led.c`、`Core/Inc/led.h`（调光），主循环映射位于 `Core/Src/main.c` 的 `USER CODE` 区域。
- 调试 API：`RC_GetPulseUs()`、`RC_GetPeriodUs()`、`RC_GetFrameCount()`、`RC_IsValid()`。
- 若想反向映射（1380µs 最亮），把 `main.c` 中 `brightness` 改为 `LED_BRIGHTNESS_MAX - brightness`。
- 若要解 CH2~CH6：每路需要单独信号线，在 CubeMX 中再配置 5 个输入捕获通道（例如 TIM3_CH2/PA7、TIM4_CH1~CH4/PB6~PB9），解码方式可复用 `rc.c`。

## 常见问题

| 现象 | 原因与处理 |
| --- | --- |
| `ST-LINK error (DEV_CONNECT_ERR)` / 探针固件版本为空 | ST-Link 被占用。停止 CLion 调试，结束任务管理器中的 `ST-LINK_gdbserver.exe` 后重试；同一时间只能有一个工具占用探针。 |
| LED 不亮或亮度不随 CH1 变化 | 检查 PA6→LED 接线与限流电阻、接收机是否上电、CH1 信号是否接到 PA0；可用 SWD 读取 `RC_GetFrameCount()` 确认是否收到帧。 |
| CH1 微调按到底，亮度变化仍很小 | 用 SWD 读 `RC_GetPulseUs()` 看微调两端实际脉宽，再按实测值修改 `rc.h` 中的 `RC_PULSE_MIN_US` / `RC_PULSE_MAX_US`（当前按 1380~1440µs 配置）。 |
| CLion 代码提示/索引异常 | `File → Reload CMake Project`；不要保留旧的 `cmake-build-*` 目录；确认选中的是 `Debug-STM32` 配置。 |
| 换电脑后构建失败 | 安装 STM32CubeCLT 并把 `GNU-tools-for-STM32\bin`、`CMake\bin`、`Ninja\bin` 加入 `PATH`，或使用 CLion 自动检测的 STM32 工具链。 |

## 当前状态

- MCU：STM32F103C8T6（中容量，64KB Flash / 20KB RAM）
- 时钟：HSE 8MHz × PLL9 = 72MHz
- 已生成 GPIO / RCC / SysTick / TIM2 / TIM3 初始化
- 已实现 DS600 CH1 PWM 解包 + PA6 LED 调光（固定范围映射、100ms 信号丢失保护）
- 待添加：CH2~CH6 解包、串口调试、舵机/电机控制
