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

## 常见问题

| 现象 | 原因与处理 |
| --- | --- |
| `ST-LINK error (DEV_CONNECT_ERR)` / 探针固件版本为空 | ST-Link 被占用。停止 CLion 调试，结束任务管理器中的 `ST-LINK_gdbserver.exe` 后重试；同一时间只能有一个工具占用探针。 |
| 烧录成功但“没有反应” | 当前 `main.c` 只有空的 `while(1)`，PA0 仅配置为 TIM2 输入捕获，没有 LED 等可见输出，属正常现象。可在 `USER CODE BEGIN 3` 中加测试代码验证。 |
| CLion 代码提示/索引异常 | `File → Reload CMake Project`；不要保留旧的 `cmake-build-*` 目录；确认选中的是 `Debug-STM32` 配置。 |
| 换电脑后构建失败 | 安装 STM32CubeCLT 并把 `GNU-tools-for-STM32\bin`、`CMake\bin`、`Ninja\bin` 加入 `PATH`，或使用 CLion 自动检测的 STM32 工具链。 |

## 当前状态

- MCU：STM32F103C8T6（中容量，64KB Flash / 20KB RAM）
- 时钟：HSE 8MHz × PLL9 = 72MHz
- 已生成 GPIO / RCC / SysTick 初始化
- 业务代码（遥控解包、串口、舵机/电机控制）待添加
