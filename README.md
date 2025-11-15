**ESP32-C3 双舵机 + 双 OLED 控制 (Ciallo 项目)**

## 演示视频

[![演示视频](https://i0.hdslb.com/bfs/archive/114890979150991.jpg)](https://www.bilibili.com/video/BV1bRgGz8E35/)

点击观看演示视频 👆

- **文件**: `Ciallo.ino`
该项目在 ESP32-C3 上实现了一个带 Web UI 的双舵机控制与双 OLED 显示系统。设备以 WiFi 热点模式运行（AP），通过浏览器访问内置网页可以对两个舵机、两个 OLED 屏幕进行控制并触发预定义任务；OLED 支持自定义位图字符和 UTF-8 文本显示（含中文和特殊字符）。

**功能概览**
- **双舵机控制**: 舵机1（GPIO10）支持角度滑块控制（0–180°）。舵机2（GPIO5）用于前进/停止/反向控制（通过写入角度 0/90/180 来表示）。
- **双 OLED（U8g2）**: 使用两个软件 I2C 总线驱动 128x64 OLED，支持自定义位图字符与 UTF-8 文本显示（中文/特殊字符）。
- **内置 Web UI**: 提供滑块、按钮、文本输入和预定义任务按钮，能够直接从浏览器控制设备。
- **预定义任务**: 多个一键任务（例如 `Ciallo`, `Welcome`, `Demo`, `Reset`, `Party`, `Cute`, `Branya`），执行一组舵机与 OLED 的状态设置。

**硬件与接线**
- **ESP32-C3 引脚**:
	- 舵机1: `GPIO10` (变量 `servoPin`)
	- 舵机2: `GPIO5`  (变量 `servoPin2`)
	- OLED1 (I2C0): SDA = `GPIO8`, SCL = `GPIO9` (对象 `u8g2_1`)
	- OLED2 (I2C1): SDA = `GPIO6`, SCL = `GPIO7` (对象 `u8g2_2`)

注意: 根据实际硬件和开发板型号调整电源和地线连接；舵机通常需要单独供电（确保共地）。

**软件 / 库 依赖**
- Arduino / PlatformIO 环境用于 ESP32-C3。
- 代码中使用的库（需在工程中安装）：
	- `WiFi.h`（ESP32 WiFi）
	- `WebServer.h`（轻量 HTTP 服务）
	- `ESP32Servo.h`（舵机控制）
	- `U8g2lib.h`（OLED 显示与位图）
	- `Wire.h`（I2C）

**WiFi & 网络**
- 默认热点 SSID: `ESP32C3-Servo-Control`
- 默认密码: `12345678` (至少 8 位)
- 默认静态 IP: `192.168.137.1`（网页显示与代码中一致）

**访问 Web UI**
1. 将主机（电脑/手机）连接到 ESP32 创建的 WiFi 热点 `ESP32C3-Servo-Control`，密码 `12345678`。
2. 在浏览器中打开 `http://192.168.137.1/`。

Web 页面具备以下交互控件：
- 舵机1: 角度滑块（0–180°）和常用角度按钮（0°, 45°, 90°, 135°, 180°）。
- 舵机2: 三个控制按钮（`逆向旋转` -> 写 0°, `停止` -> 写 90°, `正向旋转` -> 写 180°）。
- OLED1 / OLED2: 文本输入框用于设置屏显内容，支持快速插入自定义图形关键字（例如 `WAVE`, `SMILE`, `STAR`, `HEART` 等）。
- 任务面板: 若干预定义任务按钮（例如 `Ciallo`, `Welcome` 等），单击触发对应动作。

**HTTP API 端点**
- `GET /` — 返回 Web UI（HTML 页面）。
- `GET /servo?angle=<0-180>` — 设置舵机1 角度（响应：`OK` 或 `Error`）。
- `GET /servo2?angle=<0-180>` — 设置舵机2（0/90/180 分别表示逆、停、正）。
- `GET /position` — 返回当前舵机1 角度（纯文本）。
- `GET /position2` — 返回当前舵机2 角度（纯文本）。
- `GET /oled1?text=<text|CLEAR|RESET>` — 更新/清除/重置 OLED1 文本。
- `GET /oled2?text=<text|CLEAR|RESET>` — 更新/清除/重置 OLED2 文本。
- `GET /task?name=<TaskName>` — 执行预定义任务，返回任务执行结果文本。

常用示例（浏览器或 curl）:
	- 设置舵机1 到 30°: `GET http://192.168.137.1/servo?angle=30`
	- 停止舵机2: `GET http://192.168.137.1/servo2?angle=90`
	- 更新 OLED1 文本: `GET http://192.168.137.1/oled1?text=Hello%20ESP32`
	- 执行任务 `Ciallo`: `GET http://192.168.137.1/task?name=Ciallo`

**预定义任务说明（常用）**
- `Ciallo`: 舵机1 → 30°, OLED1 显示笑脸/特殊字符, OLED2 显示 `CIALLO WAVE`。
- `Welcome`: 舵机1 → 45°, 舵机2 → 135°, 显示欢迎信息。
- `Demo`: 极限位置与特效显示。
- `Reset`: 将两个舵机和两个 OLED 恢复到默认/初始状态。
- `Party`, `Cute`, `Branya` 等：触发不同的舵机、位图字符与动画组合。

**OLED 自定义字符与显示**
- 使用 `U8g2` 绘图接口，代码中定义了多个 16x16 位图（如 `wave_bitmap`, `star_bitmap`, `heart_bitmap` 等），并提供了组合绘制函数 `drawCustomChar()` 与 `drawTextWithCustomChars()`，支持在字符串中使用关键字（例如 `SMILE`, `WAVE`, `STAR`）来插入专用图形。

**部署与编译（快速指南）**
1. 在 Arduino IDE 或 PlatformIO 中打开 `Ciallo.ino`。
2. 选择目标板为支持 ESP32-C3 的开发板（例如 `ESP32C3 Dev Module`），并安装所需库（U8g2、ESP32Servo 等）。
3. 编译并上传到开发板。
4. 设备上电后，串口会打印启动信息与 WiFi 热点状态，等待几秒后在浏览器中访问 `http://192.168.137.1/`。

**注意事项与排查**
- 若舵机抖动或供电不稳，请使用外部 5V 电源并确保共享地线。
- 若 OLED 显示异常，检查 I2C 引脚连接和库版本，确认 `u8g2.begin()` 成功执行。
- 若无法连接热点，请查看串口打印（115200 波特率）以获取错误信息。
