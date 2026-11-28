#ifndef YFROBOT_KEYPAD_PASSWORD_H_
#define YFROBOT_KEYPAD_PASSWORD_H_

#include <stdint.h>

#include "YFKeypad.h"

/**
 * @brief 4X4 矩阵键盘密码输入
 * @class YFKeypadPassword
 *
 * 默认操作方式（普通模式键面）：
 *   - 数字/字母键 : 向密码缓冲区追加一个字符
 *   - '#' 短按    : 确认，与预设密码比对
 *   - '*' 短按    : 退格，删除最后输入的一位
 *   - '*' 长按    : 清空全部已输入内容（默认长按 1 秒）
 */
class YFKeypadPassword {
 public:
  /**< 密码缓冲区最大长度（可输入字符数） */
  static constexpr uint8_t kMaxLength = 16;

  /**
   * @enum Result
   * @brief Update() 的返回结果
   */
  enum Result : int8_t {
    ResNone = 0,       /**< 无按键事件 */
    ResInput = 1,      /**< 输入了一个字符 */
    ResBackspace = 2,  /**< 退格，删除了一个字符 */
    ResClear = 3,      /**< 清空了全部输入 */
    ResOK = 4,         /**< 确认，密码正确 */
    ResError = 5,      /**< 确认，密码错误 */
    ResFull = 6,       /**< 输入已达最大长度，本次按键被忽略 */
    ResEmpty = 7,      /**< 未输入任何字符就确认 */
    ResOldOK = 8,      /**< 修改密码：旧密码验证通过，请输新密码 */
    ResOldError = 9,   /**< 修改密码：旧密码错误，流程结束 */
    ResNewOK = 10,     /**< 修改密码：新密码已记录，请再输入一次 */
    ResMismatch = 11,  /**< 修改密码：两次输入不一致，流程结束 */
    ResChanged = 12,   /**< 修改密码：修改成功（仅保存在内存中） */
  };

  /**
   * @enum ChangeStep
   * @brief 修改密码流程所处的步骤
   */
  enum ChangeStep : int8_t {
    ChgIdle = 0,     /**< 不在修改流程中 */
    ChgOld = 1,      /**< 等待输入旧密码 */
    ChgNew = 2,      /**< 等待输入新密码 */
    ChgConfirm = 3,  /**< 等待再次输入新密码 */
  };

  /**
   * @enum State
   * @brief 面向界面/图形化编程的简化状态
   */
  enum State : uint8_t {
    StaIdle = 0,           /**< 空闲，等待输入 */
    StaInputting = 1,      /**< 正在输入 */
    StaUnlocked = 2,       /**< 密码正确（保持到下次输入或清空） */
    StaWrong = 3,          /**< 密码错误（保持到下次输入或清空） */
    StaFull = 4,           /**< 输入已满，等待确认 */
    StaChangeOld = 5,      /**< 改密：等待输入旧密码 */
    StaChangeOldWrong = 6, /**< 改密：旧密码错误 */
    StaChangeNew = 7,      /**< 改密：等待输入新密码 / 再次确认 */
    StaChangeMismatch = 8, /**< 改密：两次输入不一致 */
    StaChanged = 9,        /**< 改密：修改成功 */
  };

  /**
   * @brief 构造函数
   * @param [in] keypad 已创建的 YFKeypad 对象引用
   * @param [in] max_length 最大可输入字符数，1~16，默认 8
   * @param [in] password 预设密码，默认空字符串
   */
  explicit YFKeypadPassword(YFKeypad& keypad, uint8_t max_length = 8, const char* password = "");

  /**
   * @brief 设置预设密码（最多 16 位）
   * @param [in] password 密码字符串
   */
  void SetPassword(const char* password);

  /**
   * @brief 获取预设密码
   * @return 预设密码字符串
   */
  const char* GetPassword() const;

  /**
   * @brief 设置最大可输入长度
   * @param [in] max_length 1~16，超出范围会被限制
   */
  void SetMaxLength(uint8_t max_length);

  /**
   * @brief 获取最大可输入长度
   */
  uint8_t GetMaxLength() const;

  /**
   * @brief 获取当前已输入的字符数
   */
  uint8_t GetLength() const;

  /**
   * @brief 判断输入是否已达最大长度
   */
  bool IsFull() const;

  /**
   * @brief 获取当前已输入的内容
   * @return 已输入字符串（以 '\0' 结尾）
   */
  const char* GetText() const;

  /**
   * @brief 最近一次确认是否正确
   * @note 一旦有新的输入（输入、退格、清空），会重新置为 false
   */
  bool IsOK() const;

  /**
   * @brief 处理一次按键事件（内部会先调用 Keypad.Tick()）
   * @return 本次事件结果，参考枚举 @ref Result
   * @note 在 loop() 中每轮调用一次即可，不需要再单独调用 Tick()
   */
  Result Update();

  /**
   * @brief 获取最近一次 Update() 的结果
   * @return 最近一次事件结果；本轮无事件则为 ResNone
   * @note 适合图形化编程：先执行一次 Update 动作块，再用该结果做判断
   */
  Result GetLastResult() const;

  /**
   * @brief 获取简化状态（适合界面显示 / 图形化判断）
   * @return 参考枚举 @ref State
   */
  State GetState() const;

  /**
   * @brief 获取当前状态的中文提示语
   * @return 可直接显示到串口 / OLED 的 UTF-8 字符串
   */
  const char* GetHint() const;

  /**
   * @brief 清空已输入内容（不影响预设密码）
   * @note 不会退出改密流程；普通状态下清空后回到 StaIdle
   */
  void Clear();

  /**
   * @brief 开始修改密码流程（第一步验证旧密码）
   * @note 之后每轮 loop 继续调用 Update() 即可，不需要另开函数
   */
  void BeginChange();

  /**
   * @brief 退出修改密码流程（预设密码保持不变）
   */
  void CancelChange();

  /**
   * @brief 是否正在修改密码流程中
   */
  bool IsChanging() const;

  /**
   * @brief 获取修改密码流程所处步骤
   * @return 参考枚举 @ref ChangeStep
   */
  ChangeStep GetChangeStep() const;

 private:
  Result Verify();
  Result HandleChangeConfirm();

  YFKeypad& keypad_;
  char password_[kMaxLength + 1];
  char pending_[kMaxLength + 1];
  uint8_t max_length_;
  char text_[kMaxLength + 1];
  uint8_t length_;
  bool last_ok_;
  bool clear_latched_;
  bool changing_;
  ChangeStep change_step_;
  Result last_result_;
};

#endif  // YFROBOT_KEYPAD_PASSWORD_H_
