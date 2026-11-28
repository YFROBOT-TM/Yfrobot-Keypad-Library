#include "YFKeypadPassword.h"

#include <string.h>

namespace {

/**
 * @brief 限长拷贝字符串（AVR 平台无 strncpy_s）
 */
void CopyString(char* dst, const char* src, uint8_t max_length) {
  uint8_t i = 0;
  if (src != nullptr) {
    while (src[i] != '\0' && i < max_length) {
      dst[i] = src[i];
      i++;
    }
  }
  dst[i] = '\0';
}

}  // namespace

YFKeypadPassword::YFKeypadPassword(YFKeypad& keypad, uint8_t max_length, const char* password)
    : keypad_(keypad),
      max_length_(max_length),
      length_(0),
      last_ok_(false),
      clear_latched_(false),
      changing_(false),
      change_step_(ChgIdle),
      last_result_(ResNone) {
  if (max_length_ < 1) {
    max_length_ = 1;
  } else if (max_length_ > kMaxLength) {
    max_length_ = kMaxLength;
  }
  text_[0] = '\0';
  password_[0] = '\0';
  pending_[0] = '\0';
  SetPassword(password);
}

void YFKeypadPassword::SetPassword(const char* password) {
  CopyString(password_, password, kMaxLength);
  last_ok_ = false;
}

const char* YFKeypadPassword::GetPassword() const {
  return password_;
}

void YFKeypadPassword::SetMaxLength(uint8_t max_length) {
  if (max_length < 1) {
    max_length = 1;
  } else if (max_length > kMaxLength) {
    max_length = kMaxLength;
  }
  max_length_ = max_length;
  if (length_ > max_length_) {
    length_ = max_length_;
    text_[length_] = '\0';
  }
}

uint8_t YFKeypadPassword::GetMaxLength() const {
  return max_length_;
}

uint8_t YFKeypadPassword::GetLength() const {
  return length_;
}

bool YFKeypadPassword::IsFull() const {
  return length_ >= max_length_;
}

const char* YFKeypadPassword::GetText() const {
  return text_;
}

bool YFKeypadPassword::IsOK() const {
  return last_ok_;
}

void YFKeypadPassword::Clear() {
  length_ = 0;
  text_[0] = '\0';
  last_ok_ = false;
  last_result_ = ResNone;
}

YFKeypadPassword::Result YFKeypadPassword::GetLastResult() const {
  return last_result_;
}

YFKeypadPassword::State YFKeypadPassword::GetState() const {
  if (changing_) {
    switch (change_step_) {
      case ChgOld:
        return (last_result_ == ResOldError) ? StaChangeOldWrong : StaChangeOld;
      case ChgNew:
        return StaChangeNew;
      case ChgConfirm:
        return (last_result_ == ResMismatch) ? StaChangeMismatch : StaChangeNew;
      default:
        break;
    }
  }

  switch (last_result_) {
    case ResOK:
      return StaUnlocked;
    case ResError:
      return StaWrong;
    case ResFull:
      return StaFull;
    case ResChanged:
      return StaChanged;
    case ResOldError:
      return StaChangeOldWrong;
    case ResMismatch:
      return StaChangeMismatch;
    default:
      break;
  }

  return (length_ > 0) ? StaInputting : StaIdle;
}

const char* YFKeypadPassword::GetHint() const {
  switch (GetState()) {
    case StaIdle:
      return "请输入密码";
    case StaInputting:
      return "输入中";
    case StaUnlocked:
      return "密码正确";
    case StaWrong:
      return "密码错误";
    case StaFull:
      return "已输满，请按#确认";
    case StaChangeOld:
      return "请输入旧密码";
    case StaChangeOldWrong:
      return "旧密码错误";
    case StaChangeNew:
      return (change_step_ == ChgConfirm) ? "请再次输入新密码" : "请输入新密码";
    case StaChangeMismatch:
      return "两次输入不一致";
    case StaChanged:
      return "修改成功";
    default:
      return "";
  }
}

YFKeypadPassword::Result YFKeypadPassword::Verify() {
  if (length_ == 0) {
    last_ok_ = false;
    return ResEmpty;
  }
  last_ok_ = (password_[0] != '\0') && (strcmp(text_, password_) == 0);
  return last_ok_ ? ResOK : ResError;
}

YFKeypadPassword::Result YFKeypadPassword::Update() {
  // 扫描键盘（密码功能自带扫描，无需用户再调用 Tick）
  keypad_.Tick();

  Result result = ResNone;

  // '*' 长按：清空全部输入，只在长按成立时触发一次
  if (keypad_.LongPressed(YFKeypad::KEYAsterisk)) {
    if (!clear_latched_) {
      clear_latched_ = true;
      Clear();
      result = ResClear;
    }
  } else {
    clear_latched_ = false;

    // 取出本次新按下的按键编号
    const int code = keypad_.GetPressedKeyCode();
    if (code >= 0) {
      // 密码功能固定使用普通模式字符映射，与键盘当前显示模式无关
      const char key = keypad_.KeyCodeToChar(code, YFKeypad::ModeNor);

      if (key == '#') {
        result = changing_ ? HandleChangeConfirm() : Verify();
      } else if (key == '*') {
        if (length_ > 0) {
          text_[--length_] = '\0';
          last_ok_ = false;
          result = ResBackspace;
        }
      } else if (length_ >= max_length_) {
        result = ResFull;
      } else {
        text_[length_++] = key;
        text_[length_] = '\0';
        last_ok_ = false;
        result = ResInput;
      }
    }
  }

  last_result_ = result;
  return result;
}

void YFKeypadPassword::BeginChange() {
  changing_ = true;
  change_step_ = ChgOld;
  pending_[0] = '\0';
  Clear();
}

void YFKeypadPassword::CancelChange() {
  changing_ = false;
  change_step_ = ChgIdle;
  pending_[0] = '\0';
  Clear();
}

bool YFKeypadPassword::IsChanging() const {
  return changing_;
}

YFKeypadPassword::ChangeStep YFKeypadPassword::GetChangeStep() const {
  return change_step_;
}

YFKeypadPassword::Result YFKeypadPassword::HandleChangeConfirm() {
  switch (change_step_) {
    case ChgOld:
      if (length_ == 0) {
        return ResEmpty;
      }
      if (strcmp(text_, password_) == 0) {
        Clear();
        change_step_ = ChgNew;
        return ResOldOK;
      }
      CancelChange();
      return ResOldError;

    case ChgNew:
      if (length_ == 0) {
        return ResEmpty;
      }
      CopyString(pending_, text_, kMaxLength);
      Clear();
      change_step_ = ChgConfirm;
      return ResNewOK;

    case ChgConfirm:
      if (length_ == 0) {
        return ResEmpty;
      }
      if (strcmp(text_, pending_) == 0) {
        CopyString(password_, pending_, kMaxLength);
        CancelChange();
        return ResChanged;
      }
      CancelChange();
      return ResMismatch;

    default:
      return ResNone;
  }
}

