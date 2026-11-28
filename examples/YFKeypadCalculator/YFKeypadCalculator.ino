/**
 * @file YFKeypadCalculator.ino
 * @brief YFROBOT 4x4矩阵键盘 - 计算器示例（库函数版）
 * @author YFROBOT
 * @date 2026-11-19
 * @version 3.0.0
 *
 * 本示例使用库中的 YFKeypadCalculator 类实现计算器，
 * 主程序只负责"按键更新 + 显示"，运算逻辑全部在库内完成。
 *
 * 按键说明（计算器键面）：
 *   1~9 / 0 : 输入数字
 *   A(+) B(-) C(×) D(÷) : 四则运算
 *   '*'     : 小数点
 *   '#'     : 等号，得出结果
 *   '#' 长按1秒 : 清零（AC）
 *
 * 支持运算优先级：依次按 2 + 3 × 4 = 得 14
 */

#include <Wire.h>
#include <YFKeypad.h>
#include <YFKeypadCalculator.h>

YFKeypad Keypad(Wire);

// 最多输入 8 位
YFKeypadCalculator Calculator(Keypad, 8);

void setup() {
  Serial.begin(9600);
  Serial.println("YFROBOT 4x4 Matrix Keypad - Calculator Demo");
  Serial.println("keys: 0-9  A(+) B(-) C(x) D(/)  *(.)  #(=)");
  Serial.println("long press '#' 1s to clear");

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

  Serial.println("------------------------");
  Serial.println("0");
}

void loop() {
  // Update() 内部会调用 Tick() 扫描键盘，并处理一次按键事件
  YFKeypadCalculator::Result result = Calculator.Update();

  switch (result) {
    case YFKeypadCalculator::CalcDigit:
    case YFKeypadCalculator::CalcDecimal:
    case YFKeypadCalculator::CalcOperator:
      Serial.println(Calculator.GetDisplay());
      break;

    case YFKeypadCalculator::CalcEqual:
      Serial.print("= ");
      Serial.println(Calculator.GetDisplay());
      break;

    case YFKeypadCalculator::CalcError:
      Serial.println("Error (divide by zero or overflow)");
      break;

    case YFKeypadCalculator::CalcFull:
      Serial.println("max digits reached");
      break;

    case YFKeypadCalculator::CalcClear:
      Serial.println("cleared");
      Serial.println("0");
      break;

    case YFKeypadCalculator::CalcNone:
    default:
      break;
  }
}

