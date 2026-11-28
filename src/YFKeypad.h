#ifndef YFROBOT_MATRIX_KEY_BOARD_H_
#define YFROBOT_MATRIX_KEY_BOARD_H_

#include <Wire.h>
#include <stdint.h>

#include "debouncer.h"

/**
 * @brief 4X4 矩阵键盘
 * @class YFKeypad
 */
class YFKeypad {
 public:
  static constexpr uint8_t DefAddress = 0x65; /**< 0x65: 默认I2C地址 */

  /**
   * @enum Key
   * @brief 键值 - YFROBOT 4x4矩阵键盘按键映射
   */
  enum Key : uint16_t {
    KEYNone = static_cast<Key>(0),             /**< 无按键 */

    KEY1 = static_cast<Key>(1) << 0,           /**< 按键1 - 第1行第1列 */
    KEY2 = static_cast<Key>(1) << 1,           /**< 按键2 - 第1行第2列 */
    KEY3 = static_cast<Key>(1) << 2,           /**< 按键3 - 第1行第3列 */
    KEY4 = static_cast<Key>(1) << 3,           /**< 按键4 - 第2行第1列 */
    KEY5 = static_cast<Key>(1) << 4,           /**< 按键5 - 第2行第2列 */
    KEY6 = static_cast<Key>(1) << 5,           /**< 按键6 - 第2行第3列 */
    KEY7 = static_cast<Key>(1) << 6,           /**< 按键7 - 第3行第1列 */
    KEY8 = static_cast<Key>(1) << 7,           /**< 按键8 - 第3行第2列 */
    KEY9 = static_cast<Key>(1) << 8,           /**< 按键9 - 第3行第3列 */
    KEY0 = static_cast<Key>(1) << 9,           /**< 按键0 - 第4行第1列 */
    KEYAsterisk = static_cast<Key>(1) << 10,   /**< 按键* - 第4行第2列 */
    KEYNumberSign = static_cast<Key>(1) << 11, /**< 按键# - 第4行第3列 */
    KEYA = static_cast<Key>(1) << 12,          /**< 按键A - 第1行第4列 */
    KEYB = static_cast<Key>(1) << 13,          /**< 按键B - 第2行第4列 */
    KEYC = static_cast<Key>(1) << 14,          /**< 按键C - 第3行第4列 */
    KEYD = static_cast<Key>(1) << 15,          /**< 按键D - 第4行第4列 */
    
    KEYDot = KEYAsterisk,      /**< 小数点 (按键*) */
    KEYEquals = KEYNumberSign, /**< 等号 (按键#) */
    KEYPlus = KEYA,            /**< 加号 (按键A) */
    KEYMinus = KEYB,           /**< 减号 (按键B) */
    KEYMultiply = KEYC,        /**< 乘号 (按键C) */
    KEYDivide = KEYD,          /**< 除号 (按键D) */
  };

  /**
   * @enum KeyCode
   * @brief 键值编号（数字常量），便于数值比较和图形化编程使用
   * @note 编号与键面字符一一对应：
   *       0 -> '0'，1~9 -> '1'~'9'，10 -> '*'，11 -> '#'，12~15 -> A~D
   */
  enum KeyCode : int8_t {
    CodeNone = -1,  /**< 无按键（默认返回值） */
    Code0 = 0,      /**< '0' */
    Code1 = 1,      /**< '1' */
    Code2 = 2,      /**< '2' */
    Code3 = 3,      /**< '3' */
    Code4 = 4,      /**< '4' */
    Code5 = 5,      /**< '5' */
    Code6 = 6,      /**< '6' */
    Code7 = 7,      /**< '7' */
    Code8 = 8,      /**< '8' */
    Code9 = 9,      /**< '9' */
    CodeAsterisk = 10,   /**< '*' */
    CodeNumberSign = 11, /**< '#' */
    CodeA = 12,          /**< 'A' */
    CodeB = 13,          /**< 'B' */
    CodeC = 14,          /**< 'C' */
    CodeD = 15,          /**< 'D' */
  };

  /**
   * @enum KeyState
   * @brief 按键状态
   */
  enum KeyState : uint8_t {
    StaIdle,     /**< 按键空闲 */
    StaPressed,  /**< 按键被按下*/
    StaHolding,  /**< 按键被按住*/
    StaReleased, /**< 按键被弹起*/
  };

  /**
   * @enum Mode
   * @brief 键盘模式
   */
  enum Mode : uint8_t {
    ModeNor,    // 普通Normal模式：       1234567890 ABCD #* 
    ModeCal,    // 计算器Calculator模式： 1234567890 +-x/ =.
  };

  /**
   * @brief 构造函数
   * @param [in] wire TwoWire对象，默认为Wire
   * @param [in] i2c_address 键盘I2C地址，默认值为0x65
   */
  explicit YFKeypad(TwoWire& wire = Wire, const uint8_t i2c_address = DefAddress);
  
  /**
   * @brief 长按阈值（毫秒）
   */
  static constexpr uint64_t kLongPressThresholdMs = 1000;
  
  /**
   * @brief 最大按键数量
   */
  static constexpr uint8_t kMaxKeys = 16;

  /**
   * @brief 初始化
   * @return 返回true代表初始化成功，否则返回false
   */
  bool begin();

  /**
   * @brief 扫描按键，在函数loop中调用，每次循环先调用该函数再查询按键状态
   */
  void Tick();

  /**
   * @brief 查询按键是否被按下
   *
   * @param key 按键，参考枚举 @ref Key
   * @return 返回true代表按键被按下
   */
  bool Pressed(const Key key) const;

  /**
   * @brief 查询按键是否被按住（持续按下状态）
   *
   * @param key 按键，参考枚举 @ref Key
   * @return 返回true代表按键正在被按下
   */
  bool Holding(const Key key) const;
  /**
   * @brief 查询按键是否被长按（按下时间超过阈值）
   *
   * @param key 按键，参考枚举 @ref Key
   * @return 返回true代表按键被长按
   */
  bool LongPressed(const Key key) const;

  /**
   * @brief 查询按键是否被释放
   *
   * @param key 按键，参考枚举 @ref Key
   * @return 返回true代表按键被释放
   */
  bool Released(const Key key) const;

  /**
   * @brief 查询按键是否空闲
   *
   * @param key 按键，参考枚举 @ref Key
   * @return 返回true代表按键空闲
   */
  bool Idle(const Key key) const;

  /**
   * @brief 查询按键状态
   *
   * @param key 按键，参考枚举 @ref Key
   * @return 按键状态，参考枚举 @ref KeyState
   */
  KeyState GetKeyState(const Key key) const;

  /**
   * @brief 获取当前按下的按键字符
   *
   * @return 当前按下的按键字符，无按键按下返回 '\0'
   * @note 只做查询，必须先调用 Tick() 扫描；只返回本次扫描新按下的键
   */
  char GetPressedKey() const;
  char GetPressedKey(YFKeypad::Mode mode) const;

  /**
   * @brief 获取当前按下按键的键值编号
   *
   * @return 返回值参考枚举 @ref KeyCode（0~9 为数字键，10 为 *，11 为 #，12~15 为 A~D），无按键按下时返回 -1（CodeNone）
   * @note 该函数只做查询，需要先调用 Tick() 扫描键盘
   */
  int GetPressedKeyCode() const;

  /**
   * @brief 按当前键盘模式，把键值编号转换为对应字符
   *
   * @param [in] key_code 键值编号，参考枚举 @ref KeyCode
   * @return 对应字符，编号非法时返回 '\0'
   */
  char KeyCodeToChar(int key_code) const;

  /**
   * @brief 按指定键盘模式，把键值编号转换为对应字符
   *
   * @param [in] key_code 键值编号，参考枚举 @ref KeyCode
   * @param [in] mode 键盘模式，参考枚举 @ref Mode
   * @return 对应字符，编号非法时返回 '\0'
   */
  char KeyCodeToChar(int key_code, Mode mode) const;

  /**
   * @brief 把字符转换为键值编号（与 KeyCodeToChar 互逆）
   *
   * @param [in] c 按键字符
   * @param [in] mode 键盘模式，参考枚举 @ref Mode，默认普通模式
   * @return 键值编号，无法匹配时返回 -1
   */
  static int CharToKeyCode(char c, Mode mode = ModeNor);

  /**
   * @brief 设置键盘模式
   *
   * @param mode 键盘模式，参考枚举 @ref Mode
   */
  void SetMode(Mode mode);

  /**
   * @brief 获取当前键盘模式
   *
   * @return 键盘模式，参考枚举 @ref Mode
   */
  Mode GetMode() const;

 private:
  YFKeypad(const YFKeypad&) = delete;
  YFKeypad& operator=(const YFKeypad&) = delete;
  Key ReadKey();

  TwoWire& wire_ = Wire;
  const uint8_t i2c_address_ = DefAddress;
  Debouncer<Key> key_;
  Key last_key_ = KEYNone;
  Mode mode_ = ModeNor;
  
  // 按键状态跟踪（用于长按检测）
  struct KeyPressState {
    uint64_t press_time = UINT64_MAX;  // 按下时间
  };
  
  // 按键状态数组
  mutable KeyPressState key_states_[16];
  
  // 辅助函数：将按键转换为索引
  uint8_t KeyToIndex(Key key) const {
    return __builtin_ctz(static_cast<uint16_t>(key));
  }
};

#endif // YFROBOT_MATRIX_KEY_BOARD_H_