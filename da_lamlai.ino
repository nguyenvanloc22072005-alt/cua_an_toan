#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Servo.h>

// --- ĐỊNH NGHĨA CHÂN CẮM ---
#define SERVO_PIN    A0
#define BUZZER_PIN   9
#define IR_SENSOR_PIN 10  
#define BTN_MULTI_TASK A3  // Nút nhấn đa năng (Mở khi đóng, Đóng khi mở)

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo sg90;

char initial_password[5] = "1234";
char password_input[5];
uint8_t pass_index = 0;
int wrong_count = 0; 

const byte ROWS = 4; 
const byte COLS = 3; 
char keys[ROWS][COLS] = {
  {'1','2','3'}, {'4','5','6'}, {'7','8','9'}, {'*','0','#'}
};
byte rowPins[ROWS] = {8, 7, 6, 5};
byte colPins[COLS] = {4, 3, 2}; 
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

bool isDoorOpen = false;
bool personDetected = false;    
unsigned long delayStart = 0;   
bool isWaitingToClose = false;  

void setup() {
  lcd.init();
  lcd.backlight();
  sg90.attach(SERVO_PIN);
  sg90.write(90); 
  
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(IR_SENSOR_PIN, INPUT);
  pinMode(BTN_MULTI_TASK, INPUT_PULLUP);

  hienThiCho();
}

void hienThiCho() {
  lcd.clear();
  lcd.print(" NHAP MAT KHAU:");
  lcd.setCursor(6, 1);
  pass_index = 0;
  isDoorOpen = false;
  personDetected = false;
  isWaitingToClose = false;
}

void beep(int duration) {
  tone(BUZZER_PIN, 2000);
  delay(duration);
  noTone(BUZZER_PIN);
}

void closeDoor() {
  sg90.write(90);
  isDoorOpen = false;
  lcd.clear();
  lcd.print("  DA DONG CUA");
  beep(500);
  delay(1000);
  hienThiCho();
}

void unlock() {
  lcd.clear();
  lcd.print("   MO CUA...   ");
  lcd.setCursor(0, 1);
  lcd.print("DOI NGUOI VAO...");
  beep(200);
  sg90.write(180); 
  isDoorOpen = true; 
  wrong_count = 0;
  isWaitingToClose = false;
  personDetected = false;
}

void loop() {
  // 1. XỬ LÝ NÚT NHẤN ĐA NĂNG (A3)
  if (digitalRead(BTN_MULTI_TASK) == LOW) {
    delay(50); // Chống dội phím (Debounce)
    if (digitalRead(BTN_MULTI_TASK) == LOW) {
      if (!isDoorOpen) {
        unlock(); // Nếu đang đóng thì mở
      } else {
        closeDoor(); // Nếu đang mở thì đóng ngay
      }
      while(digitalRead(BTN_MULTI_TASK) == LOW); // Đợi nhả nút để tránh lặp lệnh
    }
  }

  // 2. XỬ LÝ NHẬP MẬT MÃ (Chỉ khi cửa đang đóng)
  if (!isDoorOpen) {
    char key = keypad.getKey();
    if (key) {
      beep(50);
      if (key == '*') hienThiCho();
      else if (pass_index < 4) {
        password_input[pass_index++] = key;
        lcd.print("*");
      }
      if (pass_index == 4) {
        password_input[4] = '\0';
        delay(500);
        if (strcmp(password_input, initial_password) == 0) unlock();
        else {
          wrong_count++;
          lcd.clear(); lcd.print(" SAI MAT KHAU! ");
          delay(1000);
          if (wrong_count >= 3) {
             lcd.clear(); lcd.print("SAI QUA 3 LAN!");
             for (int i = 0; i < 15; i++) { beep(400); delay(200); }
             wrong_count = 0; hienThiCho();
          } else hienThiCho();
        }
      }
    }
  } 
  
  // 3. LOGIC CẢM BIẾN HỒNG NGOẠI KHI CỬA ĐANG MỞ
  else {
    int sensorState = digitalRead(IR_SENSOR_PIN);

    if (sensorState == LOW) {
      if (!personDetected) {
        personDetected = true;
        lcd.setCursor(0, 1);
        lcd.print(" DANG CO NGUOI ");
      }
      isWaitingToClose = false; 
    } 
    else {
      if (personDetected && !isWaitingToClose) {
        isWaitingToClose = true;
        delayStart = millis();
        lcd.setCursor(0, 1);
        lcd.print("CUA DONG SAU: ");
      }
    }

    if (isWaitingToClose) {
      unsigned long elapsed = millis() - delayStart;
      
      // Hiển thị thời gian đếm ngược lên LCD (tùy chọn)
      lcd.setCursor(14, 1);
      lcd.print(5 - (elapsed / 1000));
      if (elapsed >= 5000) { // Đã đủ 5 giây
        closeDoor();
      }
    }
    
    // Nhấn '*' vẫn có thể đóng thủ công
    char key = keypad.getKey();
    if (key == '*') closeDoor();
  }
}