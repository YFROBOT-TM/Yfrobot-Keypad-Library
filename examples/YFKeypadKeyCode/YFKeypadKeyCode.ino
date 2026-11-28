/**
 * @file YFKeypadKeyCode.ino
 * @brief YFROBOT 4x4矩阵键盘 - 键值编号（数字常量）示例
 * @author YFROBOT
 * @date 2026-11-19
 * @version 3.0.0
 *
 * 本示例演示如何使用 Tick() + GetPressedKeyCode()
 * 以数字编号（0~15）的方式读取按键，无按键时返回 -1。
 * 注意：所有查询函数都不会自动扫描，必须先调用 Tick()。
 *
 * 键值编号对照（编号与字符一一对应）：
 *   0~9   -> 0 1 2 3 4 5 6 7 8 9
 *   10    -> *
 *   11    -> #
 *   12~15 -> A B C D
 */

#include <Wire.h>
#include <YFKeypad.h>

YFKeypad Keypad(Wire);

void setup() {
  Serial.begin(9600);
  Serial.println("YFROBOT 4x4 Matrix Keypad - KeyCode Demo");

#if defined(ESP32)
  Wire.begin(21, 22);  // ESP32 默认 SDA=21, SCL=22
#else
  Wire.begin();        // UNO: A4=SDA, A5=SCL
#endif

  if (!Keypad.begin()) {
    Serial.println("Keypad init failed, please check I2C connection!");
    while (1) {
      delay(10);
    }
  }

  Serial.println("Press any key...");
}

void loop() {
  // 先扫描键盘，再查询键值编号（库内所有 Get 函数都只做查询）
  Keypad.Tick();
  int key_code = Keypad.GetPressedKeyCode();

  // 无按键时返回 -1（YFKeypad::CodeNone）
  if (key_code != YFKeypad::CodeNone) {
    Serial.print("key_code = ");
    Serial.print(key_code);
    Serial.print("  , char = ");
    Serial.println(Keypad.KeyCodeToChar(key_code));
  }

  delay(10);
}

