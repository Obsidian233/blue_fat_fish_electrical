# USART1_DMA_Echo — 电脑与 STM32F103C8T6 串口通信

本工程实现 PC 与 STM32F103C8T6 最小系统板之间的双向串口通信：**电脑发什么，单片机就原样回什么（任意长度回显）**，并支持连续多帧、掉帧保护和出错自动恢复。

## 硬件连接

| STM32F103C8T6 | USB 转 TTL（CH340 / CP2102 等） |
| --- | --- |
| PA9  (USART1_TX) | RXD |
| PA10 (USART1_RX) | TXD |
| GND | GND |

- 电平为 3.3V TTL，不要直接接 RS232 的 ±12V。
- 供电：板子由 USB 或 3.3V 电源正常供电即可（若用 USB-TTL 的 3.3V 给板子供电，请确认电流足够）。
- 下载：ST-Link 接 SWD（SWDIO / SWCLK / GND / 3.3V）。

## 串口参数

- 波特率 **115200**
- 数据位 8，停止位 1，无校验，无硬件流控（8-N-1）
- 时钟：外部 8MHz 晶振，HSE × 9 = 72MHz

## 功能与行为

1. 上电后单片机先发送一条就绪提示：

   ```
   STM32F103C8T6 USART1 ready: 115200 8-N-1, echo mode
   ```
   （前后带 `\r\n`）在串口助手里看到它说明 MCU→PC 方向正常。

2. 电脑发送任意内容（中文按 UTF-8/GBK 字节原样传输，不限字符），单片机收完一帧后**原样回传**。
   - 单帧最长 `UART_RX_BUFFER_SIZE = 256` 字节；超过会按 256 字节分段。
   - 不要求以 `\r\n` 结尾：靠串口“空闲中断”判断一帧结束，发完停一下即可。
   - 回传使用独立发送队列（深度 4 帧），电脑连续快速发多帧也不会互相覆盖；队列满时丢弃最新一帧。

3. 通信异常（溢出 ORE、帧错误 FE、噪声 NE 等）后自动重新开启接收，不会导致串口永久卡死。

## 测试方法

1. 用 Keil 打开 `MDK-ARM/USART1_DMA_Echo.uvprojx`，编译并下载（或直接烧录 `MDK-ARM/USART1_DMA_Echo/USART1_DMA_Echo.hex`）。
2. 打开串口助手（SSCOM / XCOM / 正点原子串口助手等），选好对应 COM 口：
   `115200, 8, 1, None, 无流控`，打开串口。
3. 复位单片机，应收到：
   `STM32F103C8T6 USART1 ready: 115200 8-N-1, echo mode`
4. 发送 `hello`，接收区应出现 `hello`；再发送 `1234567890` 或一串中文，应原样返回。
5. 快速连发多条，回显内容完整、顺序正确。

## 实现要点（代码在 `Core/Src/main.c`）

| 部分 | 说明 |
| --- | --- |
| `UART_StartReceive()` | 启动 `HAL_UARTEx_ReceiveToIdle_DMA()`，DMA1_Channel5 接收，长度不固定，由 IDLE 空闲中断判定一帧结束；关闭 DMA 半传输中断 `HT`，避免一帧未收完就回显 |
| `HAL_UARTEx_RxEventCallback()` | 接收完成回调：把收到的 `Size` 字节拷入回显队列，并立刻重新开启下一次接收 |
| `UART_EchoQueuePush()` / `UART_EchoProcess()` | 4 帧回显队列（独立缓冲区）；主循环负责启动 DMA 发送，DMA1_Channel4 发送 |
| `HAL_UART_TxCpltCallback()` | 一帧发送完成，移动队尾，准备发送下一帧 |
| `HAL_UART_ErrorCallback()` | 串口错误时 HAL 会终止 DMA 接收，这里清错误码并重新开启接收；失败则置位 `uart_rx_restart_pending` 由主循环重试 |

## 目录内其他串口练习工程（未改动）

| 工程 | 情况 |
| --- | --- |
| `USART1_DMA_Echo` | **本工程，最终保留版本**：只做 USART1 回显，无多余外设；已补上上电提示与错误恢复 |
| `USART_Learning` | 阻塞式单字节收发 + LED 亮灭（PA1），属早期练习，带与纯串口通信无关的 LED 逻辑 |
| `random_length_echo_learning` | DMA 不定长回显练习 + LED 控制；`GPIO_PinState state` 未初始化，且仅 1 字节/帧、发完才重启接收，易丢数据 |
| `tran` | 每秒发 `Hello.` 并轮询接收控制 PA7 LED，属最早期的测试 |

## 编译验证

- 工具链：Keil MDK，ARM Compiler 6.24
- 结果：`0 Error(s), 0 Warning(s)`，程序大小 `Code=8688 RO-data=368 RW-data=12 ZI-data=2532`
