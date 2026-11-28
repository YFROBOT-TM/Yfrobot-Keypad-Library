# YFROBOT 4x4 Matrix Keypad Library

采购：https://item.taobao.com/item.htm?id=1017263570742

![YFROBOT 4x4 Matrix Keypad](./extras/keypad.png)

## 概述

YFROBOT 4x4 Matrix Keypad Library 是专为 YFROBOT 4x4 矩阵触摸键盘设计的 Arduino 库。键盘基于 VK36N16I 触摸芯片，通过 I2C 接口与主控通信，可检测按键的按下、按住、释放、长按等状态，并内置密码输入与计算器两个应用类。

## 版本说明（3.0.0）

3.0.0 统一了键盘的扫描规则：

- `Tick()` 是**唯一**的扫描入口，必须在每轮 `loop()` 中显式调用。
- 所有 `Get...()` 函数只做查询，不会自己扫描。
- 删除了会自动扫描的 `ReadKeyCode()` / `ReadKeyChar()`，避免同一次按键被扫描两次后“新按下”丢失。
- 密码类、计算器类作为复合功能，`Update()` 内部会扫描键盘；使用它们时不要再额外调用 `Tick()`。
- 密码类新增 `GetState()` / `GetHint()`，图形化编程和屏幕提示更简单。
- 密码类不再提供 EEPROM 保存接口，修改后的密码只保存在内存中，重新上电恢复构造时的默认密码。

## 产品特性

- 基于 VK36N16I 触摸芯片，触摸检测稳定
- I2C 接口通信，默认地址 0x65
- 16 个触摸按键（4x4 矩阵）
- 内置按键去抖（20ms）
- 支持按键状态检测（按下 / 按住 / 释放 / 空闲 / 长按）
- 支持**字符**与**数字键值编号**两种取值方式
- 内置**密码输入**功能（输入、退格、清空、校验、中途改密、状态提示）
- 密码修改只保存在内存中，重新上电恢复默认密码（不使用 EEPROM）
- 内置**计算器**功能（四则运算、小数点、等号、清零、运算优先级）
- 支持 Arduino UNO、ESP32、掌控板等 Arduino 兼容主板
- 无动态内存分配，AVR 平台占用资源少

## 键盘布局

```
[1] [2] [3] [A/+]
[4] [5] [6] [B/-]
[7] [8] [9] [C/×]
[0] [*/.] [#/=] [D/÷]
```

### 键值编号对照

| 编号 | 按键 | 编号 | 按键 |
|------|------|------|------|
| 0 | 0 | 10 | *（计算器模式为小数点）|
| 1 | 1 | 11 | #（计算器模式为等号）|
| 2 | 2 | 12 | A（计算器模式为 +）|
| 3 | 3 | 13 | B（计算器模式为 -）|
| 4 | 4 | 14 | C（计算器模式为 ×）|
| 5 | 5 | 15 | D（计算器模式为 ÷）|
| 6 | 6 | -1 | 无按键（默认返回值）|
| 7 | 7 | | |
| 8 | 8 | | |
| 9 | 9 | | |

## 安装

### 方法一：Arduino IDE 库管理器
1. 打开 Arduino IDE → 工具 → 管理库
2. 搜索 `Yfrobot-4x4MatrixKeypad` 并安装

### 方法二：手动安装
1. 下载 ZIP 并解压到 `Documents/Arduino/libraries`
2. 重启 Arduino IDE

## 硬件连接

### Arduino UNO R3
- VCC → 5V
- GND → GND
- SDA → A4
- SCL → A5

### ESP32
- VCC → 5V（或 3.3V，按模块标注）
- GND → GND
- SDA → GPIO21
- SCL → GPIO22

## 基本用法

```cpp
#include <Wire.h>
#include <YFKeypad.h>

YFKeypad Keypad(Wire);

void setup() {
  Serial.begin(9600);
  Wire.begin();          // ESP32: Wire.begin(21, 22)
  Keypad.begin();
}

void loop() {
  Keypad.Tick();         // 唯一扫描入口，每轮 loop 必须先调用

  char key = Keypad.GetPressedKey();   // 只查询，不扫描
  if (key != '\0') {                   // 无按键时返回 '\0'
    Serial.println(key);
  }
}
```

> **重要：** `GetPressedKey()` / `GetPressedKeyCode()` 只返回“本次 `Tick()` 扫描新按下”的按键。
> 不调用 `Tick()` 就不会刷新；同一轮里重复调用 `Tick()` 会把“新按下”边沿吃掉，导致读到空值或 `-1`。

## 键值编号（数字常量）

```cpp
void loop() {
  Keypad.Tick();                          // 先扫描
  int code = Keypad.GetPressedKeyCode();  // 再查询，无按键返回 -1（CodeNone）

  if (code != YFKeypad::CodeNone) {
    Serial.print("code = ");
    Serial.print(code);
    Serial.print(" char = ");
    Serial.println(Keypad.KeyCodeToChar(code));
  }
}
```

- `GetPressedKeyCode()`：只查询，无按键返回 **-1**（`YFKeypad::CodeNone`）
- `GetPressedKey()`：只查询，无按键返回 `'\0'`
- `KeyCodeToChar(code[, mode])`：编号 → 字符
- `YFKeypad::CharToKeyCode(char[, mode])`：字符 → 编号

键盘模式：

```cpp
Keypad.SetMode(YFKeypad::ModeNor);  // 普通模式（默认）：1~9 0 * # A B C D
Keypad.SetMode(YFKeypad::ModeCal);  // 计算器模式：  1~9 0 . = + - * /
```

## 密码输入功能

`YFKeypadPassword` 内置一个定长输入缓冲区，默认操作方式：

| 按键 | 功能 |
|------|------|
| 数字 / 字母键 | 输入一位字符 |
| `*` 短按 | 退格，删除一位 |
| `*` 长按 1 秒 | 清空全部已输入内容 |
| `#` 短按 | 确认并比对密码 |

```cpp
#include <Wire.h>
#include <YFKeypad.h>
#include <YFKeypadPassword.h>

YFKeypad Keypad(Wire);
YFKeypadPassword Password(Keypad, 4, "1234");   // 最多 4 位，密码 1234

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Keypad.begin();
}

void loop() {
  // Update() 内部已调用 Tick()，不需要再单独调用 Tick()
  switch (Password.Update()) {
    case YFKeypadPassword::ResInput:
      Serial.println(Password.GetText());
      break;
    case YFKeypadPassword::ResOK:
      Serial.println("PASSWORD OK");
      Password.Clear();
      break;
    case YFKeypadPassword::ResError:
      Serial.println("PASSWORD ERROR");
      Password.Clear();
      break;
    default:
      break;
  }
}
```

更简单的写法是直接判断状态并显示提示：

```cpp
void loop() {
  Password.Update();                 // 内部扫描

  if (Password.GetState() == YFKeypadPassword::StaUnlocked) {
    Serial.println(Password.GetHint());   // “密码正确”
    Password.Clear();
  } else if (Password.GetState() == YFKeypadPassword::StaWrong) {
    Serial.println(Password.GetHint());   // “密码错误”
    Password.Clear();
  } else {
    Serial.println(Password.GetHint());   // “请输入密码” / “输入中” / “已输满...”
  }
}
```

结果常量：

| 值 | 常量 | 含义 |
|----|------|------|
| 0 | `ResNone` | 无事件 |
| 1 | `ResInput` | 输入一位 |
| 2 | `ResBackspace` | 退格 |
| 3 | `ResClear` | 清空 |
| 4 | `ResOK` | 密码正确 |
| 5 | `ResError` | 密码错误 |
| 6 | `ResFull` | 已达最大长度 |
| 7 | `ResEmpty` | 未输入就确认 |
| 8 | `ResOldOK` | 改密：旧密码正确 |
| 9 | `ResOldError` | 改密：旧密码错误 |
| 10 | `ResNewOK` | 改密：新密码已记录 |
| 11 | `ResMismatch` | 改密：两次输入不一致 |
| 12 | `ResChanged` | 改密成功 |

简化状态 `GetState()`：

| 状态 | 含义 |
|------|------|
| `StaIdle` | 空闲，等待输入 |
| `StaInputting` | 正在输入 |
| `StaUnlocked` | 密码正确 |
| `StaWrong` | 密码错误 |
| `StaFull` | 已输满，等待 `#` 确认 |
| `StaChangeOld` | 改密：等待旧密码 |
| `StaChangeOldWrong` | 改密：旧密码错误 |
| `StaChangeNew` | 改密：等待新密码 / 再次确认 |
| `StaChangeMismatch` | 改密：两次输入不一致 |
| `StaChanged` | 改密成功 |

`GetHint()` 会返回可直接显示的中文提示，如 `请输入密码`、`输入中`、`密码正确`、`密码错误`、`已输满，请按#确认`、`请输入旧密码`、`修改成功` 等。

### 中途修改密码

运行中可以修改密码：先验证旧密码 → 输入新密码 → 再输入一次新密码确认。

| 步骤 | `GetChangeStep()` | 操作 |
|------|-------------------|------|
| 1 | `ChgOld` | 输入旧密码，按 `#` |
| 2 | `ChgNew` | 输入新密码，按 `#` |
| 3 | `ChgConfirm` | 再次输入新密码，按 `#` |

```cpp
// 触发方式由程序决定，例如长按 A 键 1 秒
if (Keypad.LongPressed(YFKeypad::KEYA) && !Password.IsChanging()) {
  Password.BeginChange();
}

void loop() {
  Password.Update();   // 修改流程中仍然使用同一个 Update()

  if (Password.IsChanging()) {
    Serial.println(Password.GetHint());
    Serial.println(Password.GetLength());
  }
}
```

- `GetChangeStep()`：当前处于哪一步，便于在屏上提示
- `CancelChange()`：随时退出修改流程，原密码不变
- 修改成功后的新密码只保存在内存中，重新上电会恢复构造时的默认密码

## 计算器功能

`YFKeypadCalculator` 内部完成数字输入、四则运算、小数点、等号与清零，支持**运算优先级**。

| 按键 | 功能 |
|------|------|
| `1`~`9`、`0` | 输入数字 |
| `A` / `B` / `C` / `D` | 加 / 减 / 乘 / 除 |
| `*` | 小数点 |
| `#` 短按 | 等号，得出结果 |
| `#` 长按 1 秒 | 清零（AC） |

```cpp
#include <Wire.h>
#include <YFKeypad.h>
#include <YFKeypadCalculator.h>

YFKeypad Keypad(Wire);
YFKeypadCalculator Calculator(Keypad, 8);   // 最多 8 位

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Keypad.begin();
}

void loop() {
  // Update() 内部已调用 Tick()，不需要再单独调用 Tick()
  switch (Calculator.Update()) {
    case YFKeypadCalculator::CalcDigit:
    case YFKeypadCalculator::CalcOperator:
      Serial.println(Calculator.GetDisplay());
      break;
    case YFKeypadCalculator::CalcEqual:
      Serial.print("= ");
      Serial.println(Calculator.GetDisplay());
      break;
    case YFKeypadCalculator::CalcError:
      Serial.println("Error");
      break;
    default:
      break;
  }
}
```

结果常量：

| 值 | 常量 | 含义 |
|----|------|------|
| 0 | `CalcNone` | 无事件 |
| 1 | `CalcDigit` | 输入数字 |
| 2 | `CalcDecimal` | 输入小数点 |
| 3 | `CalcOperator` | 输入运算符 |
| 4 | `CalcEqual` | 得出结果 |
| 5 | `CalcClear` | 清零 |
| 6 | `CalcError` | 除以 0 / 溢出 |
| 7 | `CalcFull` | 位数已满 |

## API 参考

### 构造函数

- `YFKeypad(TwoWire& wire = Wire, uint8_t i2c_address = 0x65)`

### 初始化与扫描

- `bool begin()`：初始化 I2C 连接，成功返回 true（内部重试 5 次）
- `void Tick()`：扫描键盘，必须在每轮 loop 中调用；所有查询接口都依赖它

### 按键状态

- `bool Pressed(Key key)`：刚被按下
- `bool Holding(Key key)`：正在按住
- `bool LongPressed(Key key)`：按住超过 1 秒
- `bool Released(Key key)`：刚被释放
- `bool Idle(Key key)`：空闲
- `KeyState GetKeyState(Key key)`：返回 `StaIdle / StaPressed / StaHolding / StaReleased`

### 取值

- `char GetPressedKey()` / `char GetPressedKey(Mode mode)`：本次扫描新按下按键的字符，无按键 `'\0'`
- `int GetPressedKeyCode()`：本次扫描新按下按键的编号，无按键 `-1`
- `char KeyCodeToChar(int code)` / `KeyCodeToChar(int code, Mode mode)`
- `static int CharToKeyCode(char c, Mode mode = ModeNor)`

> 3.0.0 已删除 `ReadKeyCode()` / `ReadKeyChar()`。请统一写成 `Tick()` + `GetPressedKeyCode()` / `GetPressedKey()`。

### 键枚举

`KEYNone`、`KEY1`~`KEY9`、`KEY0`、`KEYAsterisk`、`KEYNumberSign`、`KEYA`~`KEYD`，
计算器模式别名 `KEYDot`、`KEYEquals`、`KEYPlus`、`KEYMinus`、`KEYMultiply`、`KEYDivide`

### 键值编号枚举

`CodeNone = -1`、`Code0`~`Code9`、`CodeAsterisk`、`CodeNumberSign`、`CodeA`~`CodeD`

### 密码类

- `YFKeypadPassword(YFKeypad& keypad, uint8_t max_length = 8, const char* password = "")`
- `void SetPassword(const char*)` / `const char* GetPassword()`
- `void SetMaxLength(uint8_t)` / `uint8_t GetMaxLength()`
- `uint8_t GetLength()` / `bool IsFull()` / `const char* GetText()`
- `bool IsOK()`
- `Result Update()` / `void Clear()`
- `Result GetLastResult()`：最近一次 `Update()` 的结果
- `State GetState()`：面向界面/图形化的简化状态
- `const char* GetHint()`：当前状态的中文提示
- `void BeginChange()` / `void CancelChange()` / `bool IsChanging()` / `ChangeStep GetChangeStep()`

### 计算器类

- `YFKeypadCalculator(YFKeypad& keypad, uint8_t max_digits = 8)`
- `Result Update()` / `Result GetLastResult()`
- `const char* GetDisplay()` / `float GetValue()` / `bool IsError()`
- `void Clear()` / `void SetMaxDigits(uint8_t)` / `uint8_t GetMaxDigits()`

## 示例程序

- `YFKeypadDemo1`：基本按键字符读取
- `YFKeypadDemo2`：全部按键状态检测
- `YFKeypadKeyCode`：显式 `Tick()` + 读取键值编号
- `YFKeypadEvents`：按键事件写法（`Pressed()`），对应 Mixly 的“当…被按下时”帽子块
- `YFKeypadPassword`：密码输入与状态提示
- `YFKeypadPasswordChange`：密码锁 + 长按 A 中途修改密码（内存保存）
- `YFKeypadCalculator`：计算器（库函数版）

Mixly 示例与 Arduino 示例对应关系：

| Mixly 示例 | Arduino 示例 |
|------------|--------------|
| `01-基础-扫描与键值` | `YFKeypadDemo1` |
| `02-基础-编号与按键状态` | `YFKeypadDemo2` + `YFKeypadKeyCode` |
| `03-密码-最简单密码锁` | `YFKeypadPassword` |
| `04-密码-修改密码与提示` | `YFKeypadPasswordChange` |
| `05-计算器-完整示例` | `YFKeypadCalculator` |
| `06-事件-按键触发` | `YFKeypadEvents` |

## 图形化编程

Mixly 扩展库已落地 30 个积木（基础 10、按键事件 2、密码 8+3、计算器 4+3），详见随库资料中的《图形化块对接说明》《Mixly程序块使用说明-小白版》；Mind+ V1/V2 可按同一套扫描规则移植。

| 图形块 | 生成代码 | 返回 |
|--------|----------|------|
| 键盘扫描 | `Keypad.Tick()` | —（每轮必须先执行）|
| 当 键 [KEY] 被按下时（帽子块）| `if (Keypad.Pressed(YFKeypad::KEYx)) { ... }` | —（事件）|
| 当任意键被按下时（帽子块）| `if (Keypad.GetPressedKeyCode() != YFKeypad::CodeNone) { ... }` | —（事件）|
| 按键 [KEY] 是否按下 | `('1' == Keypad.GetPressedKey())` | 布尔 |
| 读取按键字符 | `Keypad.GetPressedKey()` | 字符串，空字符 = 无按键 |
| 读取按键编号 | `Keypad.GetPressedKeyCode()` | 数字，-1 = 无按键 |
| 按键值是否有效 | `Keypad.GetPressedKeyCode() != YFKeypad::CodeNone` | 布尔 |
| 更新密码输入 | `Password.Update()` | —（自带扫描）|
| 密码状态 = | `Password.GetState() == YFKeypadPassword::StaUnlocked` | 布尔 |
| 密码提示信息 | `String(Password.GetHint())` | 字符串 |
| 已输入内容 | `String(Password.GetText())` | 字符串 |
| 开始修改密码 | `Password.BeginChange()` | — |
| 是否在改密码 | `Password.IsChanging()` | 布尔 |
| 计算器更新 | `Calculator.Update()` | —（自带扫描）|
| 计算器显示 | `String(Calculator.GetDisplay())` | 字符串 |
| 计算器结果 | `Calculator.GetValue()` | 数字 |

## 故障排除

1. **读不到按键**：先在 `loop()` 中调用 `Tick()`；使用密码/计算器时不要再额外调用 `Tick()`
2. **只能读一次、之后都是 -1**：同一轮里调用了两次 `Tick()`（或 `Tick()` + `ReadKey*()` 旧写法）；一次按键只有一个“新按下”边沿
3. **串口一直打印空值**：`GetPressedKey()` 在无按键时返回 `'\0'`，请用 `key != '\0'` 或 `GetPressedKeyCode() != -1` 过滤
4. **无法通信**：用 I2C 扫描程序确认地址 0x65；检查 SDA/SCL 与上拉
5. **一次按键输出多次**：`GetPressedKey()` 是边沿触发；需连续状态请用 `Holding()`

## 测试

| 测试主控 | 测试结果 |
|----------|----------|
| Arduino UNO R3 | 成功 |
| ESP32 | 成功 |

## 更新日志

- 3.0.0：统一扫描规则，`Tick()` 为唯一扫描入口；删除 `ReadKeyCode()` / `ReadKeyChar()`；密码类新增 `GetState()` / `GetHint()` 并移除 EEPROM 保存；计算器类保持不变；新增 `YFKeypadEvents` 按键事件示例（对应 Mixly 帽子块）
- 2.2.0：新增 `YFKeypadCalculator` 计算器类（含运算优先级）；`YFKeypadPassword` 新增中途修改密码流程（`BeginChange` / `GetChangeStep`）与 EEPROM 保存；新增 `YFKeypadPasswordChange` 示例
- 2.1.1：键值编号改为与字符一一对应（0~9 对应字符 0~9，10 `*`，11 `#`，12~15 `A`~`D`），同步修正 `GetPressedKeyCode()` / `KeyCodeToChar()` / `CharToKeyCode()`
- 2.1.0：新增 `GetPressedKeyCode()` / `ReadKeyCode()` / `ReadKeyChar()` / `KeyCodeToChar()` / `CharToKeyCode()`；新增 `YFKeypadPassword` 密码输入类；新增 `YFKeypadKeyCode`、`YFKeypadPassword` 示例
- 2.0.0：重构接口（`begin` / `Tick` / `Pressed` / `Holding` / `LongPressed` / `Released` / `GetPressedKey`）
- 1.0.1：ESP32 主板兼容
- 1.0.0：支持基本的按键状态检测

## 许可

MIT，详见 LICENSE。

## 支持

- 官网：https://www.yfrobot.com/
- 淘宝：https://yfrobot.taobao.com/

---

**YFROBOT** - 让创新更简单
