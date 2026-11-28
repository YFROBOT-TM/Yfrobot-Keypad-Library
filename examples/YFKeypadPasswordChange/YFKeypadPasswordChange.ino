/**
 * @file YFKeypadPasswordChange.ino
 * @brief YFROBOT 4x4矩阵键盘 - 密码锁 + 中途修改密码示例（v3）
 * @author YFROBOT
 * @date 2026-11-23
 * @version 3.0.0
 *
 * 功能：
 *   1. 平时输入密码，'#' 确认开锁
 *   2. 长按 'A' 键 1 秒进入"修改密码"流程
 *   3. 流程：输入旧密码 '#' → 输入新密码 '#' → 再输入一次新密码 '#'
 *   4. 修改成功后，新密码只保存在内存中；重新上电会恢复为默认密码 1234
 *
 * 说明：
 *   - Password.Update() 内部会扫描键盘，不要再调用 Keypad.Tick()
 *   - GetHint() 会返回"请输入旧密码/旧密码错误/请再次输入新密码/修改成功"等提示
 */

#include <Wire.h>
#include <YFKeypad.h>
#include <YFKeypadPassword.h>

YFKeypad Keypad(Wire);

// 最多 8 位，默认密码 1234
YFKeypadPassword Password(Keypad, 8, "1234");

YFKeypadPassword::State lastState = YFKeypadPassword::StaIdle;

void setup() {
  Serial.begin(9600);
  Serial.println("YFROBOT 4x4 Matrix Keypad - Password Change Demo");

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

  Serial.println("input password, press '#' to unlock");
  Serial.println("long press 'A' 1s to change password");
}

void loop() {
  // Update() 内部会调用 Tick() 扫描键盘，并处理一次按键事件
  YFKeypadPassword::Result result = Password.Update();

  // 长按 A 进入修改密码流程（此时 Update 已经扫描过，可以直接查询）
  if (!Password.IsChanging() && Keypad.LongPressed(YFKeypad::KEYA)) {
    Password.BeginChange();
    lastState = Password.GetState();
    Serial.print("[hint] ");
    Serial.println(Password.GetHint());
    return;
  }

  YFKeypadPassword::State state = Password.GetState();

  // 状态变化时打印提示（改密流程的每一步都靠这里提示）
  if (state != lastState) {
    Serial.print("[hint] ");
    Serial.println(Password.GetHint());
    lastState = state;
  }

  // 每输入一位/退格一位，打印当前内容
  if (result == YFKeypadPassword::ResInput ||
      result == YFKeypadPassword::ResBackspace) {
    Serial.print("input: ");
    Serial.println(Password.GetText());
  }

  // 开锁成功/密码错误：提示后清空，回到待输入状态
  if (state == YFKeypadPassword::StaUnlocked ||
      state == YFKeypadPassword::StaWrong) {
    delay(10);
    Password.Clear();
    lastState = YFKeypadPassword::StaIdle;
    Serial.print("[hint] ");
    Serial.println(Password.GetHint());
  }

  // 修改成功：显示新密码，然后清空状态
  if (state == YFKeypadPassword::StaChanged) {
    Serial.print("new password = ");
    Serial.println(Password.GetPassword());
    delay(10);
    Password.Clear();
    lastState = YFKeypadPassword::StaIdle;
    Serial.print("[hint] ");
    Serial.println(Password.GetHint());
  }
}
