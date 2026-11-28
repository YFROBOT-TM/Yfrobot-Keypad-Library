/**
 * @file YFKeypadEvents.ino
 * @brief YFROBOT 4x4矩阵触摸键盘 - 按键事件示例（对应 Mixly 的“帽子块”）
 * @author YFROBOT
 * @date 2026-11-28
 * @version 3.0.0
 *
 * 本示例演示“事件式”写法：
 *   每轮 loop 先扫描一次，再用 if 判断“这一轮是不是刚按下某个键”。
 *   对应 Mixly 的两个帽子块：
 *     当 键[A] 被按下时 { ... }
 *     当任意键被按下时 { ... }
 *
 * 操作现象：
 *   按 A 键      -> 串口打印一行“A 键被按下”
 *   按其它任意键 -> 串口打印该键的字符和编号
 *
 * 重要：
 *   1. Tick() 是整个程序唯一的扫描入口，每轮 loop 只调用一次；
 *   2. Pressed() / GetPressedKey() / GetPressedKeyCode() 只做查询，不会自己扫描；
 *   3. Pressed() 只在按下的那一轮为 true，按住不放不会重复触发。
 */

#include <Wire.h>
#include <YFKeypad.h>

YFKeypad Keypad(Wire);

void setup() {
  Serial.begin(9600);
  Serial.println("YFROBOT 4x4 Matrix Keypad - Events Demo");

#if defined(ESP32)
  Wire.begin(21, 22);
#else
  Wire.begin();
#endif

  if (!Keypad.begin()) {
    Serial.println("Keypad init failed, please check I2C connection!");
    while (1) {
      delay(10);
    }
  }

  Serial.println("press 'A' or any other key...");
}

void loop() {
  // ① 扫描：整个程序只在这里扫描一次
  Keypad.Tick();

  // ② 事件一：当 A 键被按下时
  if (Keypad.Pressed(YFKeypad::KEYA)) {
    Serial.println("事件：A 键被按下 -> 这里可以换成开灯、计数、放音乐等动作");
  }

  // 想再加一个键的事件，照抄上面一段，把 KEYA 换成 KEY1、KEYB……即可
  // 注意：按 A 时上面的“A 键事件”和下面的“任意键事件”都会执行，这是正常的

  // ③ 事件二：当任意键被按下时
  int code = Keypad.GetPressedKeyCode();
  if (code != YFKeypad::CodeNone) {
    Serial.print("任意键事件：字符 = ");
    Serial.print(Keypad.GetPressedKey());
    Serial.print(" ，编号 = ");
    Serial.println(code);
  }

  // 给主循环一点喘息时间；不要超过 50ms，否则按键会觉得卡
  delay(10);
}
