#include <WiFiS3.h>  // 必须导入WiFiS3库

// ========== 全局配置（替换为你的实际信息） ==========
const char* ssid = "1801";                  // WiFi名称
const char* password = "13806431650";       // WiFi密码
const char* serverIP = "39.102.213.135";    // 服务器IP
const int serverPort = 8080;                // 服务器端口
const int flowerPin = 2;                    // 检测引脚

// ========== 全局变量/对象 ==========
WiFiClient client;                          // WiFi客户端对象
bool lastFlowerState = true;                // 初始状态（HIGH=无花）
unsigned long lastUploadTime = 0;           // 防抖时间
const unsigned long uploadInterval = 500;   // 防抖间隔500ms

// ========== 全局打印函数（所有地方可调用） ==========
void printLog(String msg) {
  Serial.print("[");
  Serial.print(millis());
  Serial.print("] ");
  Serial.println(msg);
}

// ========== 核心上传函数（修复200响应解析） ==========
bool uploadStatusByGET(String status) {
  // 检查WiFi连接
  if (WiFi.status() != WL_CONNECTED) {
    printLog("WiFi断连，重连...");
    WiFi.disconnect();
    WiFi.begin(ssid, password);
    delay(1000);
    if (WiFi.status() != WL_CONNECTED) {
      printLog("WiFi重连失败");
      return false;
    }
  }

  // 构建GET请求URL（编码空格，避免解析错误）
  String encodedStatus = status;
  encodedStatus.replace(" ", "%20");
  String url = "/flower_upload.php?status=" + encodedStatus;
  printLog("请求URL：" + url);

  // 连接服务器
  if (!client.connect(serverIP, serverPort)) {
    printLog("服务器连接失败");
    client.stop();
    return false;
  }

  // 发送标准GET请求
  client.print("GET ");
  client.print(url);
  client.print(" HTTP/1.1\r\n");
  client.print("Host: "); client.print(serverIP); client.print("\r\n");
  client.print("Connection: close\r\n\r\n");

  // 跳过响应头，只读取正文（修复200响应解析）
  String response = "";
  bool headerEnded = false;
  delay(500);
  
  while (client.available()) {
    String line = client.readStringUntil('\n');
    if (line == "\r") {  // 响应头和正文的分隔符
      headerEnded = true;
      continue;
    }
    if (headerEnded) {
      response = line;
      break;
    }
  }
  client.stop();

  // 打印响应并判断结果
  printLog("服务器正文响应：" + response);
  bool success = response.indexOf("上传成功") != -1;
  if (success) {
    printLog("✅ 上传成功：" + status);
  } else {
    printLog("❌ 上传失败 | 响应：" + response);
  }
  return success;
}

// ========== 初始化函数 ==========
void setup() {
  // 初始化串口（调试用）
  Serial.begin(9600);
  while (!Serial) delay(10);  // 等待串口连接
  printLog("Arduino启动（终极修复版）");

  // 初始化检测引脚
  pinMode(flowerPin, INPUT_PULLUP);
  printLog("检测引脚初始化：" + String(flowerPin));

  // 连接WiFi（15秒超时）
  WiFi.begin(ssid, password);
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 15000) {
    delay(500);
    printLog("WiFi连接中...");
  }

  // 首次上传初始状态
  if (WiFi.status() == WL_CONNECTED) {
    printLog("WiFi连接成功 | IP：" + WiFi.localIP().toString());
    bool pinState = digitalRead(flowerPin) == LOW;
    uploadStatusByGET(pinState ? "有花" : "无花");
  } else {
    printLog("WiFi连接失败！");
  }
}

// ========== 主循环 ==========
void loop() {
  // 防抖：500ms内仅检测一次状态
  if (millis() - lastUploadTime < uploadInterval) {
    delay(10);
    return;
  }
  lastUploadTime = millis();

  // 读取引脚状态
  bool currentPin = digitalRead(flowerPin);
  bool currentState = (currentPin == LOW);  // LOW=有花，HIGH=无花
  printLog("引脚状态：" + String(currentPin) + "（LOW=有花）");

  // 状态变化时触发上传
  if (currentState != lastFlowerState) {
    lastFlowerState = currentState;
    String status = currentState ? "有花" : "无花";
    printLog("状态变化：" + status);

    // 上传重试（最多2次）
    int retry = 0;
    while (retry < 2 && !uploadStatusByGET(status)) {
      retry++;
      printLog("重试上传（第" + String(retry) + "次）");
      delay(500);
    }
  }
  delay(100);
}