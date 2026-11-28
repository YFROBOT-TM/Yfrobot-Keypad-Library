#ifndef YFROBOT_KEYPAD_CALCULATOR_H_
#define YFROBOT_KEYPAD_CALCULATOR_H_

#include <stdint.h>

#include "YFKeypad.h"

/**
 * @brief 4X4 矩阵键盘计算器
 * @class YFKeypadCalculator
 *
 * 使用计算器键面映射（A=+ B=- C=× D=÷  *=.  #==）：
 *   - 1~9 / 0 : 输入数字
 *   - A / B / C / D : 加 / 减 / 乘 / 除
 *   - '*' ：小数点
 *   - '#' ：等号，得出结果
 *   - '#' 长按 1 秒 ：清零（AC）
 *
 * 支持四则运算优先级，例如依次按 2 + 3 × 4 = 得 14。
 */
class YFKeypadCalculator {
 public:
  /**< 最多可输入的数字位数 */
  static constexpr uint8_t kMaxDigits = 8;
  /**< 运算栈深度 */
  static constexpr uint8_t kMaxOperands = 8;
  /**< 显示缓冲区长度 */
  static constexpr uint8_t kDisplaySize = 16;

  /**
   * @enum Result
   * @brief Update() 的返回结果
   */
  enum Result : int8_t {
    CalcNone = 0,      /**< 无按键事件 */
    CalcDigit = 1,     /**< 输入了一位数字 */
    CalcDecimal = 2,   /**< 输入了小数点 */
    CalcOperator = 3,  /**< 输入了运算符 + - * / */
    CalcEqual = 4,     /**< 按了等号，已得出结果 */
    CalcClear = 5,     /**< 清零（长按等号） */
    CalcError = 6,     /**< 出错（除以 0、数值溢出） */
    CalcFull = 7,      /**< 输入位数已满，本次按键被忽略 */
  };

  /**
   * @brief 构造函数
   * @param [in] keypad 已创建的 YFKeypad 对象引用
   * @param [in] max_digits 最多可输入位数，1~8，默认 8
   */
  explicit YFKeypadCalculator(YFKeypad& keypad, uint8_t max_digits = kMaxDigits);

  /**
   * @brief 处理一次按键事件（内部会先调用 Keypad.Tick()）
   * @return 本次事件结果，参考枚举 @ref Result
   * @note 在 loop() 中每轮调用一次即可，不需要再单独调用 Tick()
   */
  Result Update();

  /**
   * @brief 获取最近一次 Update() 的结果
   * @return 最近一次事件结果；本轮无事件则为 CalcNone
   */
  Result GetLastResult() const;

  /**
   * @brief 获取当前显示内容
   * @return 显示字符串，如 "12.5"、"Error"
   */
  const char* GetDisplay() const;

  /**
   * @brief 获取当前显示对应的数值
   * @return 数值，出错时返回 0
   */
  float GetValue() const;

  /**
   * @brief 是否处于出错状态
   */
  bool IsError() const;

  /**
   * @brief 清零（AC），清除所有输入与运算状态
   */
  void Clear();

  /**
   * @brief 设置最多可输入位数
   * @param [in] max_digits 1~8
   */
  void SetMaxDigits(uint8_t max_digits);

  /**
   * @brief 获取最多可输入位数
   */
  uint8_t GetMaxDigits() const;

 private:
  Result InputDigit(char key);
  Result InputDecimal();
  Result InputOperator(char op);
  Result InputEqual();

  void ClearAll();
  void PushValue(float value);
  bool ReduceTop();
  bool ReduceAll();
  void SetDisplayNumber(float value);
  void SetDisplayText(const char* text);
  bool Apply(float a, char op, float b, float* result) const;
  uint8_t DigitCount() const;

  YFKeypad& keypad_;
  uint8_t max_digits_;

  float values_[kMaxOperands];
  uint8_t value_count_;
  char ops_[kMaxOperands];
  uint8_t op_count_;

  char entry_[kMaxDigits + 2];
  uint8_t entry_len_;
  bool has_entry_;

  bool error_;
  bool just_equal_;
  bool clear_latched_;

  float last_value_;
  float value_;
  char display_[kDisplaySize];
  Result last_result_type_;
};

#endif  // YFROBOT_KEYPAD_CALCULATOR_H_
