/**
 * @file YFKeypadPassword.ino
 * @brief YFROBOT 4x4矩阵键盘 - 密码输入示例（v3 简化状态版）
 * @author YFROBOT
 * @date 2026-11-23
 * @version 3.0.0
 *
 * 本示例演示如何使用 YFKeypadPassword 实现密码输入与校验。
 *
 * 操作方式：
 *   数字/字母键 : 输入一位字符
 *   '*' 短按    : 退格（删除一位）
 *   '*' 长按1秒 : 清空全部输入
 *   '#' 短按    : 确认并比对密码
 *
 * 本示例使用 GetState() + GetHint()：
 *   - GetState() 返回“输入中/密码正确/密码错误/已输满”等简化状态
 *   - GetHint()  返回可直接显示的中文提示
 * 密码类 Update() 内部会自己扫描键盘，不需要再调用 Keypad.Tick()。
 */

#include <Wire.h>
#include <YFKeypad.h>
#include <YFKeypadPassword.h>

YFKeypad Keypad(Wire);

// 最多输入 4 位，预设密码 "1234"
YFKeypadPassword Password(Keypad, 4, "1234");

YFKeypadPassword::State lastState = YFKeypadPassword::StaIdle;

void setup() {
  Serial.begin(9600);
  Serial.println("YFROBOT 4x4 Matrix Keypad - Password Demo");
  Serial.println("Input password (4 digits), press '#' to confirm");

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
}

void loop() {
  // Update() 内部会调用 Tick() 扫描键盘，并处理一次按键事件
  YFKeypadPassword::Result result = Password.Update();
  YFKeypadPassword::State state = Password.GetState();

  // 状态发生变化时，打印中文提示
  if (state != lastState) {
    Serial.print("[hint] ");
    Serial.println(Password.GetHint());
    lastState = state;
  }

  // 每输入一位/退格一位，打印当前内容
  if (result == YFKeypadPassword::ResInput ||
      result == YFKeypadPassword::ResBackspace) {
    Serial.print("input: ");
    Serial.print(Password.GetText());
    Serial.print("  (");
    Serial.print(Password.GetLength());
    Serial.println("/4)");
  }

  // 验证结束后清空，回到待输入状态
  if (state == YFKeypadPassword::StaUnlocked ||
      state == YFKeypadPassword::StaWrong) {
    delay(10);
    Password.Clear();
    lastState = YFKeypadPassword::StaIdle;
    Serial.print("[hint] ");
    Serial.println(Password.GetHint());
  }
}
