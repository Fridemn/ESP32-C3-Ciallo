#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <U8g2lib.h>

// ESP32-C3 WiFi舵机控制程序 - 带OLED显示 - 支持中文和特殊字符

// 任务配置结构体 - 移到函数声明之前
struct Task {
  String name;
  int servo1Angle;
  int servo2Angle;
  String oled1Text;
  String oled2Text;
};

// 函数声明
void handleRoot();
void handleServo();
void handleServo2();
void handlePosition();
void handlePosition2();
void handleOLEDText1();
void handleOLEDText2();
void updateOLED1();
void updateOLED2();
void displayCustomText1();
void displayCustomText2();
void initOLEDs();
void handleTask();
void executeTask(Task task);
void setServo2State(int value);
void drawScaledPixel(U8G2 &display, int x, int y, bool isSet);
void drawScaledBitmap(U8G2 &display, int startX, int startY, const unsigned char* bitmap);
void drawScaledBitmapMirror(U8G2 &display, int startX, int startY, const unsigned char* bitmap);
void drawScaledBitmapSmaller(U8G2 &display, int startX, int startY, const unsigned char* bitmap);
void drawScaledBitmapSmallerMirror(U8G2 &display, int startX, int startY, const unsigned char* bitmap);
void drawCustomChar(U8G2 &display, int x, int y, const char* charType);
void drawTextWithCustomChars(U8G2 &display, int startX, int startY, String text);

// 创建舵机对象
Servo myServo;
Servo myServo2;

// OLED显示屏配置 - 双OLED支持 - U8g2库
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// ESP32-C3 GPIO引脚配置
// 第一个OLED - I2C0总线
#define SDA1_PIN 8
#define SCL1_PIN 9

// 第二个OLED - I2C1总线  
#define SDA2_PIN 6
#define SCL2_PIN 7

// 创建U8g2对象 - 支持中文和特殊字符
U8G2_SSD1306_128X64_NONAME_1_SW_I2C u8g2_1(U8G2_R0, SCL1_PIN, SDA1_PIN, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_1_SW_I2C u8g2_2(U8G2_R0, SCL2_PIN, SDA2_PIN, U8X8_PIN_NONE);

// WiFi热点配置
const char* ssid = "ESP32C3-Servo-Control";   // 热点名称
const char* password = "12345678";            // 热点密码（至少8位）

// 网络配置
IPAddress local_IP(192, 168, 137, 1);        // ESP32的IP地址
IPAddress gateway(192, 168, 137, 1);         // 网关
IPAddress subnet(255, 255, 255, 0);          // 子网掩码

// 创建Web服务器对象
WebServer server(80);

// ESP32-C3 舵机配置
const int servoPin = 10;                     // 第一个舵机连接到GPIO10
const int servoPin2 = 5;                     // 第二个舵机连接到GPIO5
int servoPosition = 90;                      // 第一个舵机初始位置（90度）
int servoPosition2 = 90;                     // 第二个舵机初始位置（90度）

// OLED自定义文本配置
String customText1 = "";                     // OLED1自定义文本
String customText2 = "";                     // OLED2自定义文本
bool showCustomText1 = false;                // 是否显示OLED1自定义文本
bool showCustomText2 = false;                // 是否显示OLED2自定义文本

// ...existing bitmap and character definitions...
static const unsigned char wave_bitmap[] U8X8_PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0xE0, 0x08, 0x90, 0x0F, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char left_bracket_bitmap[] U8X8_PROGMEM = {
    0x00, 0x03, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00,
    0x80, 0x00, 0xC0, 0x00, 0xC0, 0x00, 0xC0, 0x00,
    0xC0, 0x00, 0xC0, 0x00, 0x80, 0x00, 0x80, 0x00,
    0x80, 0x01, 0x00, 0x01, 0x00, 0x03, 0x00, 0x00
};

static const unsigned char right_bracket_bitmap[] U8X8_PROGMEM = {
    0x40, 0x00, 0xC0, 0x00, 0x80, 0x00, 0x80, 0x01,
    0x80, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x01, 0x80, 0x01, 0x80, 0x01,
    0x80, 0x00, 0xC0, 0x00, 0x40, 0x00, 0x00, 0x00
};

static const unsigned char angle_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08,
    0x00, 0x04, 0x00, 0x02, 0x00, 0x01, 0x80, 0x00,
    0x40, 0x00, 0x20, 0x00, 0x10, 0x00, 0xF8, 0x0F,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char dot_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x01, 0x80, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char omega_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18,
    0x08, 0x10, 0x8C, 0x31, 0x8C, 0x31, 0x8C, 0x31,
    0x8C, 0x31, 0x8C, 0x31, 0xD8, 0x1B, 0x70, 0x0E,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char less_than_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0C, 0x00, 0x07, 0xC0, 0x01, 0x70, 0x00,
    0xE0, 0x01, 0x00, 0x07, 0x00, 0x0C, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char greater_than_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x60, 0x00, 0x80, 0x01, 0x00, 0x06, 0x00, 0x06,
    0x80, 0x03, 0x60, 0x00, 0x10, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char star_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x80, 0x00,
    0x80, 0x00, 0xC0, 0x01, 0xFC, 0x01, 0xF8, 0x1F,
    0xF0, 0x07, 0xE0, 0x03, 0xE0, 0x03, 0x60, 0x07,
    0x30, 0x06, 0x10, 0x04, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char heart_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x0F, 0x18, 0x0C,
    0x18, 0x08, 0x18, 0x08, 0x18, 0x08, 0x18, 0x08,
    0x18, 0x08, 0x18, 0x08, 0x18, 0x08, 0x18, 0x08,
    0x18, 0x0C, 0xF8, 0x0F, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char note_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x0F, 0x18, 0x0C,
    0x18, 0x08, 0x18, 0x08, 0x18, 0x08, 0x18, 0x08,
    0x18, 0x08, 0x18, 0x08, 0x18, 0x08, 0x18, 0x08,
    0x18, 0x0C, 0xF8, 0x0F, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char check_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x0F, 0x18, 0x0C,
    0x18, 0x08, 0x18, 0x08, 0x18, 0x08, 0x18, 0x08,
    0x18, 0x08, 0x18, 0x08, 0x18, 0x08, 0x18, 0x08,
    0x18, 0x0C, 0xF8, 0x0F, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char arc_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xC0, 0x03, 0x30, 0x0C, 0x18, 0x18,
    0x08, 0x10, 0x08, 0x10, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static const unsigned char branya_bitmap[] U8X8_PROGMEM = {
    0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x3F, 0xF0, 0x3F,
    0xF0, 0x3F, 0xF0, 0x3F, 0xF0, 0x3F, 0xF0, 0x3F,
    0xF0, 0x3F, 0xF0, 0x3F, 0xF0, 0x3F, 0xF0, 0x3F,
    0xE0, 0x1F, 0xC0, 0x0F, 0x00, 0x00, 0x00, 0x00
};

// HTML网页内容 - 更新为ESP32-C3引脚信息
const char* htmlPage = R"rawstring(
<html><head><title>ESP32-C3 双舵机控制</title><meta charset="UTF-8"><style>
body{font-family:Arial,'Microsoft YaHei','Segoe UI Emoji',sans-serif;text-align:center;padding:20px;background:#f0f0f0}
.c{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:8px;box-shadow:0 2px 4px rgba(0,0,0,0.1)}
h2{color:#333;margin-bottom:20px}
.servo-group{border:2px solid #ddd;margin:15px 0;padding:15px;border-radius:8px;background:#f9f9f9}
.servo-title{font-size:18px;font-weight:bold;margin-bottom:10px;color:#04AA6D}
.angle-display{font-size:24px;font-weight:bold;color:#04AA6D;margin:10px 0}
input[type="range"]{width:100%;margin:15px 0;height:8px;border-radius:5px;background:#ddd;outline:none}
input[type="text"]{font-family:Arial,'Microsoft YaHei','Segoe UI Emoji',sans-serif}
.buttons{margin:15px 0}
button{background:#04AA6D;color:white;padding:10px 16px;border:none;border-radius:6px;margin:3px;cursor:pointer;font-size:12px}
button:hover{background:#037a4d}
.status{margin-top:20px;padding:15px;background:#e8f5e8;border-radius:4px;font-size:14px}
.special-chars{margin:10px 0;padding:10px;background:#f0f8ff;border-radius:4px;font-size:12px}
.char-btn{background:#5cb85c;padding:5px 8px;margin:2px;font-size:11px;border-radius:3px}
.task-section{margin:20px 0;padding:20px;background:#fff3cd;border:2px solid #ffeaa7;border-radius:8px}
.task-btn{background:#e17055;color:white;padding:12px 20px;margin:5px;font-size:14px;font-weight:bold;border-radius:8px;border:none;cursor:pointer;transition:all 0.3s}
.task-btn:hover{background:#d63031;transform:translateY(-2px)}
.task-info{font-size:12px;color:#666;margin-top:10px;line-height:1.4}
</style></head><body><div class="c">
<h2>🎛️ ESP32-C3 双舵机控制系统</h2>

<div class="servo-group">
<div class="servo-title">🔧 舵机1 (GPIO10) - 180°</div>
<div class="angle-display"><span id="angle1">90</span>°</div>
<input type="range" id="slider1" min="0" max="180" value="90" oninput="setServo1(this.value)">
<div class="buttons">
<button onclick="setPos1(0)">0°</button>
<button onclick="setPos1(45)">45°</button>
<button onclick="setPos1(90)">90°</button>
<button onclick="setPos1(135)">135°</button>
<button onclick="setPos1(180)">180°</button>
</div>
</div>

<div class="servo-group">
<div class="servo-title">⚙️ 舵机2 (GPIO5) - 360°</div>
<div class="angle-display">状态: <span id="status2">静止</span></div>
<div class="buttons">
<button onclick="controlServo2('reverse')">逆向旋转</button>
<button onclick="controlServo2('stop')">停止</button>
<button onclick="controlServo2('forward')">正向旋转</button>
</div>
</div>

<div class="task-section">
<div class="servo-title">🚀 预定义任务执行</div>
<div class="buttons">
<button class="task-btn" onclick="executeTask('Ciallo')">🌟 Ciallo</button>
<button class="task-btn" onclick="executeTask('Welcome')">👋 Welcome</button>
<button class="task-btn" onclick="executeTask('Demo')">🎭 Demo</button>
<button class="task-btn" onclick="executeTask('Reset')">🔄 Reset</button>
<button class="task-btn" onclick="executeTask('Party')">🎉 Party</button>
<button class="task-btn" onclick="executeTask('Cute')">😊 Cute</button>
<button class="task-btn" onclick="executeTask('Branya')">ᗜ Branya</button>
</div>
<div class="task-info">
<strong>任务说明：</strong><br>
🌟 Ciallo: 舵机1→30°, OLED1显示笑脸, OLED2显示"Ciallo~"<br>
👋 Welcome: 舵机1→45°, 舵机2→135°, 显示欢迎信息<br>
🎭 Demo: 演示模式 - 极限位置 + 特效显示<br>
🔄 Reset: 复位所有设备到初始状态<br>
🎉 Party: 派对模式 - 反向位置 + 庆祝特效<br>
😊 Cute: 可爱模式 - OLED1显示"<", OLED2显示">"<br>
ᗜ Branya: 激动模式 - 两个OLED都显示大"ᗜ"
</div>
</div>

<div class="status">
📡 WiFi热点: ESP32C3-Servo-Control<br>
🌐 IP地址: 192.168.137.1<br>
🎯 舵机1: GPIO10 | 舵机2: GPIO5<br>
📱 OLED1: I2C0 数据(8) 时钟(9)<br>
📱 OLED2: I2C1 数据(6) 时钟(7)
</div>

<div class="servo-group">
<div class="servo-title">📱 OLED1 自定义显示 (支持自定义字符)</div>
<input type="text" id="oledText1" placeholder="输入OLED1显示内容..." maxlength="40" style="width:100%;padding:10px;margin:10px 0;border:1px solid #ddd;border-radius:4px;">
<div class="special-chars">
快速插入自定义字符：
<button class="char-btn" onclick="insertChar1('CIALLO')">CIALLO</button>
<button class="char-btn" onclick="insertChar1('WAVE')">波浪～</button>
<button class="char-btn" onclick="insertChar1('SMILE')">笑脸</button>
<button class="char-btn" onclick="insertChar1('STAR')">星星★</button>
<button class="char-btn" onclick="insertChar1('HEART')">爱心♡</button>
<button class="char-btn" onclick="insertChar1('NOTE')">音符♪</button>
<button class="char-btn" onclick="insertChar1('CHECK')">对勾✓</button>
<button class="char-btn" onclick="insertChar1('BRANYA')">ᗜ</button>
</div>
<div class="buttons">
<button onclick="setOLEDText1()">更新OLED1</button>
<button onclick="clearOLED1()">清除OLED1</button>
<button onclick="resetOLED1()">恢复默认</button>
<button onclick="setCialloDemo1()">Ciallo示例</button>
</div>
</div>

<div class="servo-group">
<div class="servo-title">📱 OLED2 自定义显示 (支持自定义字符)</div>
<input type="text" id="oledText2" placeholder="输入OLED2显示内容..." maxlength="40" style="width:100%;padding:10px;margin:10px 0;border:1px solid #ddd;border-radius:4px;">
<div class="special-chars">
快速插入系统符号：
<button class="char-btn" onclick="insertChar2('ESP32 STAR')">ESP32运行★</button>
<button class="char-btn" onclick="insertChar2('STATUS CHECK')">状态✓</button>
<button class="char-btn" onclick="insertChar2('SYSTEM NOTE')">系统♪</button>
<button class="char-btn" onclick="insertChar2('CONNECT HEART')">连接♡</button>
<button class="char-btn" onclick="insertChar2('BRANYA')">ᗜ</button>
</div>
<div class="buttons">
<button onclick="setOLEDText2()">更新OLED2</button>
<button onclick="clearOLED2()">清除OLED2</button>
<button onclick="resetOLED2()">恢复默认</button>
<button onclick="setCialloDemo2()">自定义示例</button>
</div>
</div>

</div>
<script>
// ...existing JavaScript functions...
function setServo1(v){
  document.getElementById('angle1').innerText=v;
  fetch('/servo?angle='+v);
}
function setPos1(v){
  document.getElementById('slider1').value=v;
  setServo1(v);
}
function controlServo2(action){
  let value;
  let statusText;
  if(action === 'forward'){
    value = 180;
    statusText = '正向旋转';
  } else if(action === 'reverse'){
    value = 0;
    statusText = '逆向旋转';
  } else {
    value = 90;
    statusText = '静止';
  }
  document.getElementById('status2').innerText = statusText;
  fetch('/servo2?angle=' + value);
}
function setOLEDText1(){
  var text = document.getElementById('oledText1').value;
  if(text.length > 0){
    fetch('/oled1?text=' + encodeURIComponent(text));
  }
}
function clearOLED1(){
  fetch('/oled1?text=CLEAR');
  document.getElementById('oledText1').value = '';
}
function resetOLED1(){
  fetch('/oled1?text=RESET');
  document.getElementById('oledText1').value = '';
}
function setOLEDText2(){
  var text = document.getElementById('oledText2').value;
  if(text.length > 0){
    fetch('/oled2?text=' + encodeURIComponent(text));
  }
}
function clearOLED2(){
  fetch('/oled2?text=CLEAR');
  document.getElementById('oledText2').value = '';
}
function resetOLED2(){
  fetch('/oled2?text=RESET');
  document.getElementById('oledText2').value = '';
}
function insertChar1(char){
  var input = document.getElementById('oledText1');
  input.value += char;
}
function insertChar2(char){
  var input = document.getElementById('oledText2');
  input.value += char;
}
function setSpecialDemo1(){
  document.getElementById('oledText1').value = 'Ciallo～(∠・ω< )';
  setOLEDText1();
}
function setSpecialDemo2(){
  document.getElementById('oledText2').value = 'ESP32运行中★(｡◕∀◕｡)';
  setOLEDText2();
}
function setCialloDemo1(){
  document.getElementById('oledText1').value = 'CIALLO WAVE SMILE';
  setOLEDText1();
}
function setCialloDemo2(){
  document.getElementById('oledText2').value = 'ESP32 STAR CHECK';
  setOLEDText2();
}
function executeTask(taskName) {
  fetch('/task?name=' + encodeURIComponent(taskName))
    .then(response => response.text())
    .then(data => {
      console.log('Task executed:', data);
      updateServoDisplay();
    })
    .catch(error => {
      console.error('Error executing task:', error);
    });
}
function updateServoDisplay() {
  fetch('/position').then(r=>r.text()).then(d=>{
    document.getElementById('angle1').innerText=d;
    document.getElementById('slider1').value=d;
  });
  fetch('/position2').then(r=>r.text()).then(d=>{
    let statusText = '静止';
    if(d == 0) statusText = '逆向旋转';
    else if(d == 180) statusText = '正向旋转';
    document.getElementById('status2').innerText=statusText;
  });
}
window.onload=function(){
  fetch('/position').then(r=>r.text()).then(d=>{
    document.getElementById('angle1').innerText=d;
    document.getElementById('slider1').value=d;
  });
  fetch('/position2').then(r=>r.text()).then(d=>{
    let statusText = '静止';
    if(d == 0) statusText = '逆向旋转';
    else if(d == 180) statusText = '正向旋转';
    document.getElementById('status2').innerText=statusText;
  });
}
</script></body></html>
)rawstring";

// 预定义任务列表
Task predefinedTasks[] = {
  {"Ciallo", 30, 90, "SMILE", "CIALLO WAVE"},
  {"Welcome", 45, 135, "STAR HEART", "ESP32 CHECK"},
  {"Demo", 0, 180, "CIALLO NOTE", "HEART STAR"},
  {"Reset", 90, 90, "", ""},
  {"Party", 180, 0, "STAR STAR STAR", "NOTE HEART NOTE"},
  {"Cute", 90, 90, "FULLSCREEN_GREATER_MIRROR", "FULLSCREEN_GREATER"},
  {"Branya", 90, 90, "FULLSCREEN_BRANYA_MIRROR", "FULLSCREEN_BRANYA"}
};

const int taskCount = 7;

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32-C3 Servo Control Starting...");
  
  // 初始化U8g2 OLED显示屏
  initOLEDs();
  
  // 初始化舵机
  myServo.attach(servoPin);
  Serial.println("Servo 1 initializing sequence...");
  myServo.write(60);
  delay(500);
  myServo.write(120);
  delay(500);
  myServo.write(servoPosition);

  myServo2.attach(servoPin2);
  setServo2State(servoPosition2);
  Serial.println("Both servos initialized on ESP32-C3");
  
  // 配置WiFi热点
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_IP, gateway, subnet);
  WiFi.softAP(ssid, password, 1, 0, 4);
  Serial.println("WiFi AP started on ESP32-C3");
  
  // 配置路由
  server.on("/", handleRoot);
  server.on("/servo", handleServo);
  server.on("/servo2", handleServo2);
  server.on("/position", handlePosition);
  server.on("/position2", handlePosition2);
  server.on("/oled1", handleOLEDText1);
  server.on("/oled2", handleOLEDText2);
  server.on("/task", handleTask);
  
  server.begin();
  Serial.println("Web server started on ESP32-C3");
  
  // 更新两个OLED显示
  updateOLED1();
  updateOLED2();
}

// ...existing loop() function...
void loop() {
  server.handleClient();
  
  // 每5秒更新一次第二个OLED的系统信息
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 5000) {
    updateOLED2();
    lastUpdate = millis();
  }
  
  delay(10);
}

// ...existing handler functions...
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleServo() {
  if (server.hasArg("angle")) {
    int angle = server.arg("angle").toInt();
    if (angle >= 0 && angle <= 180) {
      servoPosition = angle;
      myServo.write(servoPosition);
      updateOLED1();
      updateOLED2();
      server.send(200, "text/plain", "OK");
    } else {
      server.send(400, "text/plain", "Error");
    }
  } else {
    server.send(400, "text/plain", "Error");
  }
}

void handlePosition() {
  server.send(200, "text/plain", String(servoPosition));
}

void handleServo2() {
  if (server.hasArg("angle")) {
    int angle = server.arg("angle").toInt();
    if (angle >= 0 && angle <= 180) {
      setServo2State(angle);
      updateOLED1();
      updateOLED2();
      server.send(200, "text/plain", "OK");
    } else {
      server.send(400, "text/plain", "Error");
    }
  } else {
    server.send(400, "text/plain", "Error");
  }
}

void handlePosition2() {
  server.send(200, "text/plain", String(servoPosition2));
}

void handleOLEDText1() {
  if (server.hasArg("text")) {
    String text = server.arg("text");
    
    if (text == "CLEAR") {
      showCustomText1 = false;
      u8g2_1.clearDisplay();
      u8g2_1.sendBuffer();
      server.send(200, "text/plain", "OLED1 Cleared");
    } else if (text == "RESET") {
      showCustomText1 = false;
      updateOLED1();
      server.send(200, "text/plain", "OLED1 Reset");
    } else {
      customText1 = text;
      showCustomText1 = true;
      displayCustomText1();
      server.send(200, "text/plain", "OLED1 Updated");
    }
  } else {
    server.send(400, "text/plain", "No text parameter");
  }
}

void handleOLEDText2() {
  if (server.hasArg("text")) {
    String text = server.arg("text");
    
    if (text == "CLEAR") {
      showCustomText2 = false;
      u8g2_2.clearDisplay();
      u8g2_2.sendBuffer();
      server.send(200, "text/plain", "OLED2 Cleared");
    } else if (text == "RESET") {
      showCustomText2 = false;
      updateOLED2();
      server.send(200, "text/plain", "OLED2 Reset");
    } else {
      customText2 = text;
      showCustomText2 = true;
      displayCustomText2();
      server.send(200, "text/plain", "OLED2 Updated");
    }
  } else {
    server.send(400, "text/plain", "No text parameter");
  }
}

// ...existing custom drawing functions...
void drawScaledPixel(U8G2 &display, int x, int y, bool isSet) {
  if (isSet) {
    for (int dy = 0; dy < 7; dy++) {
      for (int dx = 0; dx < 7; dx++) {
        display.drawPixel(x + dx, y + dy);
      }
    }
  }
}

void drawScaledBitmap(U8G2 &display, int startX, int startY, const unsigned char* bitmap) {
  for (int row = 0; row < 16; row++) {
    for (int col = 0; col < 16; col++) {
      int byteIndex = (row * 2) + (col / 7);
      int bitPos = col % 7;
      bool pixelSet = (pgm_read_byte(&bitmap[byteIndex]) & (1 << bitPos)) != 0;
      drawScaledPixel(display, startX + col * 7, startY + row * 7, pixelSet);
    }
  }
}

void drawScaledBitmapMirror(U8G2 &display, int startX, int startY, const unsigned char* bitmap) {
  for (int row = 0; row < 16; row++) {
    for (int col = 0; col < 16; col++) {
      int byteIndex = (row * 2) + (col / 8);
      int bitPos = col % 8;
      bool pixelSet = (pgm_read_byte(&bitmap[byteIndex]) & (1 << bitPos)) != 0;
      int mirroredCol = 15 - col;
      drawScaledPixel(display, startX + mirroredCol * 7, startY + row * 7, pixelSet);
    }
  }
}

void drawCustomChar(U8G2 &display, int x, int y, const char* charType) {
  if (strcmp(charType, "WAVE") == 0) {
    display.drawXBM(x, y, 16, 16, wave_bitmap);
  } else if (strcmp(charType, "SMILE") == 0) {
    display.drawXBM(x, y, 16, 16, left_bracket_bitmap);
    display.drawXBM(x+16, y, 16, 16, angle_bitmap);
    display.drawXBM(x+32, y, 16, 16, dot_bitmap);
    display.drawXBM(x+48, y, 16, 16, omega_bitmap);
    display.drawXBM(x+64, y, 16, 16, less_than_bitmap);
    display.drawXBM(x+80, y, 16, 16, right_bracket_bitmap);
    display.drawXBM(x+96, y, 16, 16, arc_bitmap);
    display.drawXBM(x+112, y, 16, 16, star_bitmap);
  } else if (strcmp(charType, "STAR") == 0) {
    display.drawXBM(x, y, 16, 16, star_bitmap);
  } else if (strcmp(charType, "HEART") == 0) {
    display.drawXBM(x, y, 16, 16, heart_bitmap);
  } else if (strcmp(charType, "NOTE") == 0) {
    display.drawXBM(x, y, 16, 16, note_bitmap);
  } else if (strcmp(charType, "CHECK") == 0) {
    display.drawXBM(x, y, 16, 16, check_bitmap);
  } else if (strcmp(charType, "ARC") == 0) {
    display.drawXBM(x, y, 16, 16, arc_bitmap);
  } else if (strcmp(charType, "FULLSCREEN_LESS") == 0) {
    int centerX = (128 - 96) / 2;
    int centerY = (64 - 64) / 2;
    int offsetY = (96 - 64) / 2;
    drawScaledBitmap(display, centerX, centerY - offsetY, less_than_bitmap);
  } else if (strcmp(charType, "FULLSCREEN_GREATER") == 0) {
    int centerX = (128 - 96) / 2;
    int centerY = (64 - 64) / 2;
    int offsetY = (96 - 64) / 2;
    drawScaledBitmap(display, centerX, centerY - offsetY, greater_than_bitmap);
  } else if (strcmp(charType, "FULLSCREEN_GREATER_MIRROR") == 0) {
    int centerX = (128 - 96) / 2;
    int centerY = (64 - 64) / 2;
    int offsetY = (96 - 64) / 2;
    drawScaledBitmapMirror(display, centerX, centerY - offsetY, greater_than_bitmap);
  } else if (strcmp(charType, "BRANYA") == 0) {
    display.drawXBM(x, y, 16, 16, branya_bitmap);
  } else if (strcmp(charType, "FULLSCREEN_BRANYA") == 0) {
    int centerX = (128 - 80) / 2;
    int centerY = (64 - 80) / 2;
    drawScaledBitmapSmaller(display, centerX, centerY, branya_bitmap);
  } else if (strcmp(charType, "FULLSCREEN_BRANYA_MIRROR") == 0) {
    int centerX = (128 - 80) / 2;
    int centerY = (64 - 80) / 2;
    drawScaledBitmapSmallerMirror(display, centerX, centerY, branya_bitmap);
  }
}

void drawScaledBitmapSmallerMirror(U8G2 &display, int startX, int startY, const unsigned char* bitmap) {
  for (int row = 0; row < 16; row++) {
    for (int col = 0; col < 16; col++) {
      int byteIndex = (row * 2) + (col / 8);
      int bitPos = col % 8;
      bool pixelSet = (pgm_read_byte(&bitmap[byteIndex]) & (1 << bitPos)) != 0;
      int mirroredCol = 15 - col;
      if (pixelSet) {
        for (int dy = 0; dy < 5; dy++) {
          for (int dx = 0; dx < 5; dx++) {
            display.drawPixel(startX + mirroredCol * 5 + dx, startY + row * 5 + dy);
          }
        }
      }
    }
  }
}

void drawScaledBitmapSmaller(U8G2 &display, int startX, int startY, const unsigned char* bitmap) {
  for (int row = 0; row < 16; row++) {
    for (int col = 0; col < 16; col++) {
      int byteIndex = (row * 2) + (col / 8);
      int bitPos = col % 8;
      bool pixelSet = (pgm_read_byte(&bitmap[byteIndex]) & (1 << bitPos)) != 0;
      if (pixelSet) {
        for (int dy = 0; dy < 5; dy++) {
          for (int dx = 0; dx < 5; dx++) {
            display.drawPixel(startX + col * 5 + dx, startY + row * 5 + dy);
          }
        }
      }
    }
  }
}

void drawTextWithCustomChars(U8G2 &display, int startX, int startY, String text) {
  // ...existing text drawing implementation...
  if (text == "FULLSCREEN_LESS") {
    drawCustomChar(display, 0, 0, "FULLSCREEN_LESS");
    return;
  } else if (text == "FULLSCREEN_GREATER") {
    drawCustomChar(display, 0, 0, "FULLSCREEN_GREATER");
    return;
  } else if (text == "FULLSCREEN_GREATER_MIRROR") {
    drawCustomChar(display, 0, 0, "FULLSCREEN_GREATER_MIRROR");
    return;
  } else if (text == "FULLSCREEN_BRANYA") {
    drawCustomChar(display, 0, 0, "FULLSCREEN_BRANYA");
    return;
  } else if (text == "FULLSCREEN_BRANYA_MIRROR") {
    drawCustomChar(display, 0, 0, "FULLSCREEN_BRANYA_MIRROR");
    return;
  }
  
  int totalWidth = 0;
  int totalHeight = 16;
  int lineCount = 1;
  String word = "";
  
  for (int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    
    if (c == ' ' || i == text.length()) {
      if (word.length() > 0) {
        int wordWidth = 0;
        
        if (word == "CIALLO") {
          wordWidth = 60;
        } else if (word == "WAVE") {
          wordWidth = 20;
        } else if (word == "SMILE") {
          wordWidth = 128;
        } else if (word == "STAR" || word == "HEART" || word == "NOTE" || word == "CHECK" || word == "ARC" || word == "BRANYA") {
          wordWidth = 20;
        } else {
          wordWidth = word.length() * 10;
        }
        
        if (totalWidth + wordWidth > 120 && totalWidth > 0) {
          lineCount++;
          totalWidth = wordWidth;
        } else {
          totalWidth += wordWidth;
        }
        
        word = "";
      }
      if (c == ' ' && totalWidth > 0) totalWidth += 10;
    } else {
      word += c;
    }
  }
  
  totalHeight = lineCount * 16;
  
  int centerX = (128 - totalWidth) / 2;
  int centerY = (64 - totalHeight) / 2 + 16;
  
  if (centerX < 0) centerX = 0;
  if (centerY < 16) centerY = 16;
  
  int x = centerX;
  int y = centerY;
  word = "";
  
  for (int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    
    if (c == ' ' || i == text.length()) {
      if (word.length() > 0) {
        if (word == "CIALLO") {
          display.setCursor(x, y);
          display.print("Ciallo");
          x += 60;
        } else if (word == "WAVE") {
          drawCustomChar(display, x, y-12, "WAVE");
          x += 20;
        } else if (word == "SMILE") {
          int smileX = (128 - 128) / 2;
          if (smileX < 0) smileX = 0;
          drawCustomChar(display, smileX, y-12, "SMILE");
          x = centerX;
          y += 16;
          if (y > 60) break;
          continue;
        } else if (word == "STAR") {
          drawCustomChar(display, x, y-12, "STAR");
          x += 20;
        } else if (word == "HEART") {
          drawCustomChar(display, x, y-12, "HEART");
          x += 20;
        } else if (word == "NOTE") {
          drawCustomChar(display, x, y-12, "NOTE");
          x += 20;
        } else if (word == "CHECK") {
          drawCustomChar(display, x, y-12, "CHECK");
          x += 20;
        } else if (word == "ARC") {
          drawCustomChar(display, x, y-12, "ARC");
          x += 20;
        } else if (word == "BRANYA") {
          drawCustomChar(display, x, y-12, "BRANYA");
          x += 20;
        } else {
          display.setCursor(x, y);
          display.print(word);
          x += word.length() * 10;
        }
        word = "";
      }
      if (c == ' ') x += 10;
    } else {
      word += c;
    }
    
    if (x > 110 && word.length() == 0) {
      x = centerX;
      y += 16;
      if (y > 60) break;
    }
  }
}

void initOLEDs() {
  Serial.println("Initializing OLEDs on ESP32-C3 with U8g2...");
  
  u8g2_1.begin();
  u8g2_1.enableUTF8Print();
  Serial.println("OLED1 (U8g2) initialized on ESP32-C3 with custom character support!");
  
  u8g2_2.begin();
  u8g2_2.enableUTF8Print();
  Serial.println("OLED2 (U8g2) initialized on ESP32-C3 with custom character support!");
  
  u8g2_1.setFont(u8g2_font_10x20_tf);
  u8g2_1.firstPage();
  do {
    u8g2_1.setCursor(0, 16);
    u8g2_1.print("OLED1");
    drawCustomChar(u8g2_1, 55, 2, "STAR");
    u8g2_1.setCursor(0, 32);
    u8g2_1.print("ESP32-C3");
    u8g2_1.setCursor(0, 48);
    u8g2_1.print("Ciallo");
    drawCustomChar(u8g2_1, 65, 34, "WAVE");
    drawCustomChar(u8g2_1, 85, 34, "NOTE");
  } while (u8g2_1.nextPage());
  
  u8g2_2.setFont(u8g2_font_10x20_tf);
  u8g2_2.firstPage();
  do {
    u8g2_2.setCursor(0, 16);
    u8g2_2.print("OLED2");
    drawCustomChar(u8g2_2, 55, 2, "STAR");
    u8g2_2.setCursor(0, 32);
    u8g2_2.print("Status");
    u8g2_2.setCursor(0, 48);
    u8g2_2.print("Ready");
    drawCustomChar(u8g2_2, 55, 34, "HEART");
    drawCustomChar(u8g2_2, 75, 34, "CHECK");
  } while (u8g2_2.nextPage());
  
  delay(3000);
}

void updateOLED1() {
  if (showCustomText1) {
    return;
  }
  
  u8g2_1.setFont(u8g2_font_10x20_tf);
  u8g2_1.firstPage();
  do {
    u8g2_1.setCursor(0, 16);
    u8g2_1.print("Servo");
    
    u8g2_1.setCursor(0, 32);
    u8g2_1.print("1:");
    u8g2_1.print(servoPosition);
    u8g2_1.print("d");
    
    u8g2_1.setCursor(0, 48);
    u8g2_1.print("2:");
    if (servoPosition2 == 90) {
      u8g2_1.print("Stop");
    } else if (servoPosition2 > 90) {
      u8g2_1.print("Fwd");
    } else {
      u8g2_1.print("Rev");
    }
  } while (u8g2_1.nextPage());
  
  Serial.print("OLED1 updated on ESP32-C3, servo1: ");
  Serial.print(servoPosition);
  Serial.print(", servo2: ");
  Serial.println(servoPosition2);
}

void updateOLED2() {
  if (showCustomText2) {
    return;
  }
  
  u8g2_2.setFont(u8g2_font_10x20_tf);
  u8g2_2.firstPage();
  do {
    u8g2_2.setCursor(0, 16);
    u8g2_2.print("WiFi");
    
    u8g2_2.setCursor(0, 32);
    u8g2_2.print("C3");
    
    u8g2_2.setCursor(0, 48);
    u8g2_2.print("Run:");
    u8g2_2.print(millis() / 1000);
  } while (u8g2_2.nextPage());
  
  Serial.print("OLED2 updated on ESP32-C3, uptime: ");
  Serial.print(millis() / 1000);
  Serial.println("s");
}

void displayCustomText1() {
  u8g2_1.setFont(u8g2_font_10x20_tf);
  u8g2_1.firstPage();
  do {
    if (customText1.length() == 0) {
      u8g2_1.setCursor(20, 32);
      u8g2_1.print("Empty");
    } else {
      drawTextWithCustomChars(u8g2_1, 0, 16, customText1);
    }
  } while (u8g2_1.nextPage());
  
  Serial.println("OLED1 displaying custom text with special chars (centered) on ESP32-C3: " + customText1);
}

void displayCustomText2() {
  u8g2_2.setFont(u8g2_font_10x20_tf);
  u8g2_2.firstPage();
  do {
    if (customText2.length() == 0) {
      u8g2_2.setCursor(20, 32);
      u8g2_2.print("Empty");
    } else {
      drawTextWithCustomChars(u8g2_2, 0, 16, customText2);
    }
  } while (u8g2_2.nextPage());
  
  Serial.println("OLED2 displaying custom text with special chars (centered) on ESP32-C3: " + customText2);
}

void handleTask() {
  if (server.hasArg("name")) {
    String taskName = server.arg("name");
    
    Task* selectedTask = nullptr;
    for (int i = 0; i < taskCount; i++) {
      if (predefinedTasks[i].name == taskName) {
        selectedTask = &predefinedTasks[i];
        break;
      }
    }
    
    if (selectedTask != nullptr) {
      executeTask(*selectedTask);
      server.send(200, "text/plain", "Task '" + taskName + "' executed successfully on ESP32-C3");
      
      Serial.println("Executing task on ESP32-C3: " + taskName);
      Serial.println("Servo1: " + String(selectedTask->servo1Angle) + "°");
      Serial.println("Servo2: " + String(selectedTask->servo2Angle) + "°");
      Serial.println("OLED1: " + selectedTask->oled1Text);
      Serial.println("OLED2: " + selectedTask->oled2Text);
    } else {
      server.send(404, "text/plain", "Task not found");
    }
  } else {
    server.send(400, "text/plain", "No task name provided");
  }
}

void executeTask(Task task) {
  servoPosition = task.servo1Angle;
  myServo.write(servoPosition);
  setServo2State(task.servo2Angle);
  
  if (task.oled1Text.length() > 0) {
    customText1 = task.oled1Text;
    showCustomText1 = true;
    displayCustomText1();
  } else {
    showCustomText1 = false;
    updateOLED1();
  }
  
  if (task.oled2Text.length() > 0) {
    customText2 = task.oled2Text;
    showCustomText2 = true;
    displayCustomText2();
  } else {
    showCustomText2 = false;
    updateOLED2();
  }
  
  delay(100);
}

void setServo2State(int value) {
  servoPosition2 = value;
  if (value == 90) { // Stop command
    if (myServo2.attached()) {
      myServo2.detach();
    }
  } else { // Movement command
    if (!myServo2.attached()) {
      myServo2.attach(servoPin2);
    }
    myServo2.write(value);
  }
}
