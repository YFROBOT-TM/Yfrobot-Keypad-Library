#include "YFKeypadCalculator.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {

/**
 * @brief 运算符优先级
 */
int Precedence(char op) {
  return (op == '*' || op == '/') ? 2 : 1;
}

}  // namespace

YFKeypadCalculator::YFKeypadCalculator(YFKeypad& keypad, uint8_t max_digits)
    : keypad_(keypad),
      max_digits_(max_digits),
      value_count_(0),
      op_count_(0),
      entry_len_(0),
      has_entry_(false),
      error_(false),
      just_equal_(false),
      clear_latched_(false),
      last_value_(0),
      value_(0),
      last_result_type_(CalcNone) {
  if (max_digits_ < 1) {
    max_digits_ = 1;
  } else if (max_digits_ > kMaxDigits) {
    max_digits_ = kMaxDigits;
  }
  ClearAll();
}

void YFKeypadCalculator::ClearAll() {
  value_count_ = 0;
  op_count_ = 0;
  entry_len_ = 0;
  entry_[0] = '\0';
  has_entry_ = false;
  error_ = false;
  just_equal_ = false;
  last_value_ = 0;
  value_ = 0;
  SetDisplayText("0");
  last_result_type_ = CalcNone;
}

void YFKeypadCalculator::Clear() {
  ClearAll();
}

void YFKeypadCalculator::SetMaxDigits(uint8_t max_digits) {
  if (max_digits < 1) {
    max_digits = 1;
  } else if (max_digits > kMaxDigits) {
    max_digits = kMaxDigits;
  }
  max_digits_ = max_digits;
  if (entry_len_ > max_digits_) {
    entry_len_ = max_digits_;
    entry_[entry_len_] = '\0';
  }
}

uint8_t YFKeypadCalculator::GetMaxDigits() const {
  return max_digits_;
}

uint8_t YFKeypadCalculator::DigitCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < entry_len_; i++) {
    if (entry_[i] != '.') {
      count++;
    }
  }
  return count;
}

void YFKeypadCalculator::SetDisplayText(const char* text) {
  uint8_t i = 0;
  if (text != nullptr) {
    while (text[i] != '\0' && i < kDisplaySize - 1) {
      display_[i] = text[i];
      i++;
    }
  }
  display_[i] = '\0';
}

void YFKeypadCalculator::SetDisplayNumber(float value) {
  if (value == 0) {
    value = 0;  // 消除 -0
  }

  // 用 String 格式化，兼容 AVR / ESP32（避免 printf 浮点支持差异）
  String text(value, 3);

  // 去掉末尾的 0 与小数点
  while (text.length() > 0 && text.charAt(text.length() - 1) == '0') {
    text.remove(text.length() - 1);
  }
  if (text.length() > 0 && text.charAt(text.length() - 1) == '.') {
    text.remove(text.length() - 1);
  }
  if (text.length() == 0 || text == "-0") {
    text = "0";
  }

  SetDisplayText(text.c_str());
  value_ = value;
}

bool YFKeypadCalculator::Apply(float a, char op, float b, float* result) const {
  switch (op) {
    case '+':
      *result = a + b;
      break;
    case '-':
      *result = a - b;
      break;
    case '*':
      *result = a * b;
      break;
    case '/':
      if (b == 0) {
        return false;
      }
      *result = a / b;
      break;
    default:
      return false;
  }

  if (isinf(*result) || isnan(*result)) {
    return false;
  }
  return true;
}

void YFKeypadCalculator::PushValue(float value) {
  if (value_count_ < kMaxOperands) {
    values_[value_count_++] = value;
  }
}

bool YFKeypadCalculator::ReduceTop() {
  if (op_count_ == 0 || value_count_ < 2) {
    return true;
  }

  const float b = values_[value_count_ - 1];
  const float a = values_[value_count_ - 2];
  const char op = ops_[op_count_ - 1];

  float result = 0;
  if (!Apply(a, op, b, &result)) {
    error_ = true;
    SetDisplayText("Error");
    value_count_ = 0;
    op_count_ = 0;
    has_entry_ = false;
    entry_len_ = 0;
    entry_[0] = '\0';
    return false;
  }

  value_count_--;
  values_[value_count_ - 1] = result;
  op_count_--;
  return true;
}

bool YFKeypadCalculator::ReduceAll() {
  while (op_count_ > 0) {
    if (!ReduceTop()) {
      return false;
    }
  }
  return true;
}

YFKeypadCalculator::Result YFKeypadCalculator::InputDigit(char key) {
  if (error_ || just_equal_) {
    ClearAll();
  }

  if (!has_entry_) {
    entry_len_ = 0;
    entry_[0] = '\0';
    has_entry_ = true;
  }

  // 前导 0 直接替换，避免出现 "012"
  if (entry_len_ == 1 && entry_[0] == '0') {
    entry_len_ = 0;
  }

  if (DigitCount() >= max_digits_) {
    return CalcFull;
  }

  entry_[entry_len_++] = key;
  entry_[entry_len_] = '\0';
  SetDisplayText(entry_);
  value_ = atof(entry_);
  return CalcDigit;
}

YFKeypadCalculator::Result YFKeypadCalculator::InputDecimal() {
  if (error_ || just_equal_) {
    ClearAll();
  }

  if (!has_entry_) {
    entry_len_ = 0;
    entry_[entry_len_++] = '0';
    entry_[entry_len_++] = '.';
    entry_[entry_len_] = '\0';
    has_entry_ = true;
    SetDisplayText(entry_);
    value_ = 0;
    return CalcDecimal;
  }

  // 已有小数点则忽略
  if (strchr(entry_, '.') != nullptr) {
    return CalcNone;
  }

  if (DigitCount() >= max_digits_) {
    return CalcFull;
  }

  entry_[entry_len_++] = '.';
  entry_[entry_len_] = '\0';
  SetDisplayText(entry_);
  return CalcDecimal;
}

YFKeypadCalculator::Result YFKeypadCalculator::InputOperator(char op) {
  if (error_) {
    return CalcError;
  }

  // 连续按运算符：替换上一个运算符
  if (!has_entry_ && op_count_ > 0) {
    ops_[op_count_ - 1] = op;
    just_equal_ = false;
    return CalcOperator;
  }

  float value = 0;
  if (has_entry_) {
    value = atof(entry_);
    has_entry_ = false;
  } else if (value_count_ == 0) {
    value = last_value_;
  } else {
    value = values_[value_count_ - 1];
  }

  PushValue(value);

  // 弹出优先级不低于当前运算符的运算
  while (op_count_ > 0 && Precedence(ops_[op_count_ - 1]) >= Precedence(op)) {
    if (!ReduceTop()) {
      return CalcError;
    }
  }

  if (op_count_ < kMaxOperands) {
    ops_[op_count_++] = op;
  }

  entry_len_ = 0;
  entry_[0] = '\0';
  just_equal_ = false;

  SetDisplayNumber(values_[value_count_ - 1]);
  return CalcOperator;
}

YFKeypadCalculator::Result YFKeypadCalculator::InputEqual() {
  if (error_) {
    return CalcError;
  }

  if (has_entry_) {
    PushValue(atof(entry_));
    has_entry_ = false;
  } else if (value_count_ == 0) {
    PushValue(last_value_);
  }

  if (!ReduceAll()) {
    return CalcError;
  }

  last_value_ = values_[0];
  value_count_ = 0;
  op_count_ = 0;
  entry_len_ = 0;
  entry_[0] = '\0';
  just_equal_ = true;

  SetDisplayNumber(last_value_);
  return CalcEqual;
}

YFKeypadCalculator::Result YFKeypadCalculator::Update() {
  keypad_.Tick();

  Result result = CalcNone;

  // '#' 长按：清零，只在长按成立时触发一次
  if (keypad_.LongPressed(YFKeypad::KEYNumberSign)) {
    if (!clear_latched_) {
      clear_latched_ = true;
      ClearAll();
      result = CalcClear;
    }
  } else {
    clear_latched_ = false;

    const int code = keypad_.GetPressedKeyCode();
    if (code >= 0) {
      // 计算器固定使用计算器键面映射，与键盘当前模式无关
      const char key = keypad_.KeyCodeToChar(code, YFKeypad::ModeCal);

      if (key >= '0' && key <= '9') {
        result = InputDigit(key);
      } else if (key == '.') {
        result = InputDecimal();
      } else if (key == '+' || key == '-' || key == '*' || key == '/') {
        result = InputOperator(key);
      } else if (key == '=') {
        result = InputEqual();
      }
    }
  }

  last_result_type_ = result;
  return result;
}

YFKeypadCalculator::Result YFKeypadCalculator::GetLastResult() const {
  return last_result_type_;
}

const char* YFKeypadCalculator::GetDisplay() const {
  return display_;
}

float YFKeypadCalculator::GetValue() const {
  return error_ ? 0 : value_;
}

bool YFKeypadCalculator::IsError() const {
  return error_;
}
