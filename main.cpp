
#include <ESP8266WiFi.h>      
#include <ESP8266HTTPClient.h> 
#include <ArduinoJson.h>      

const char* ssid = "hang_phong";                             // Tên Wi-Fi
const char* password = "16102012";                           // Mật khẩu Wi-Fi
const char* server_ip = "192.168.1.4";                       // Địa chỉ IP của server
const int server_port = 5000;                                // Cổng server
const char* update_endpoint = "/update";                     // Endpoint để gửi dữ liệu

// --- FUNCTION PROTOTYPE ---
void connectWiFi(); 

// --- SETUP ---
void setup() {
  Serial.begin(115200);
  delay(100); // Đợi Serial khởi tạo
  
  connectWiFi(); // Kết nối Wi-Fi
  Serial.println("=========================================");
  Serial.println("Chờ dữ liệu từ STM32...");
}

// --- HÀM KẾT NỐI WI-FI ---
void connectWiFi() {
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFailed to connect to WiFi. Retrying in loop...");
  }
}

// --- HÀM GỬI DỮ LIỆU LÊN SERVER ---
void sendDataToServer(float temp, float hum) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Mất kết nối WiFi, đang thử kết nối lại...");
    connectWiFi();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Không thể kết nối WiFi, bỏ qua gửi dữ liệu.");
      return;
    }
  }

  WiFiClient client;
  HTTPClient http;
  
  // Tạo đối tượng JSON với bộ nhớ tĩnh
  JsonDocument jsonDocument; // Sử dụng JsonDocument thay vì StaticJsonDocument
  jsonDocument["temperature"] = temp;
  jsonDocument["humidity"] = hum;

  String jsonData;
  serializeJson(jsonDocument, jsonData);

  // Tạo URL server
  String serverPath = "http://" + String(server_ip) + ":" + String(server_port) + update_endpoint;
  
  Serial.print("Gửi dữ liệu đến: ");
  Serial.println(serverPath);
  Serial.print("Dữ liệu JSON: ");
  Serial.println(jsonData);

  // Khởi tạo yêu cầu HTTP
  if (!http.begin(client, serverPath)) {
    Serial.println("Không thể khởi tạo kết nối HTTP.");
    http.end();
    return;
  }
  
  http.addHeader("Content-Type", "application/json");

  // Gửi yêu cầu POST
  int httpResponseCode = http.POST(jsonData);

  if (httpResponseCode > 0) {
    Serial.printf("Server phản hồi mã: %d\n", httpResponseCode);
    String response = http.getString();
    Serial.print("Phản hồi từ server: ");
    Serial.println(response);
  } else {
    Serial.printf("Gửi dữ liệu thất bại, mã lỗi: %s\n", http.errorToString(httpResponseCode).c_str());
  }

  http.end(); // Đóng kết nối
  Serial.println("-----------------------------------------");
}

// --- LOOP ---
void loop() {
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    data.trim();
    
    Serial.print("Dữ liệu nhận được: ");
    Serial.println(data);

    // Parse dữ liệu dạng "TEMP:xx.x,HUM:yy.y"
    if (data.startsWith("TEMP:") && data.indexOf(",HUM:") != -1) {
      float tempValue, humValue;
      int parsed = sscanf(data.c_str(), "TEMP:%f,HUM:%f", &tempValue, &humValue);
      
      if (parsed == 2 && !isnan(tempValue) && !isnan(humValue)) {
        Serial.println("Parse thành công -> Temp: " + String(tempValue) + ", Hum: " + String(humValue));
        sendDataToServer(tempValue, humValue);
      } else {
        Serial.println("Parse dữ liệu thất bại hoặc dữ liệu không hợp lệ.");
      }
    } else {
      Serial.println("Dữ liệu không đúng định dạng: " + data);
    }
  }

  // Kiểm tra kết nối Wi-Fi định kỳ (mỗi 30 giây)
  static unsigned long lastWiFiCheck = 0;
  if (millis() - lastWiFiCheck > 30000) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi ngắt kết nối, đang thử kết nối lại...");
      connectWiFi();
    }
    lastWiFiCheck = millis();
  }

  // Ngăn chặn loop chạy quá nhanh
  delay(100);
}