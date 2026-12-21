#pragma once
// 예 / 아니오 창의 모델: y 예 · n · Esc · ← 아니오 · Enter 기본값. 위험한 일 (danger) 은 빨간 틀.
#include <functional>
#include <string>

#include "srf_viz/core/presentation/dialogs/dialog_model.hpp"
#include "srf_viz/core/ui_spec.hpp"

namespace srf_viz::core {

class ConfirmDialogModel final : public DialogModel {
 public:
  ConfirmDialogModel(ConfirmSpec spec, std::function<void(bool)> done);

  [[nodiscard]] const std::string& question() const { return spec_.question; }
  Outcome on_key(const Key& key) override;
  [[nodiscard]] std::string footer() const override;
  [[nodiscard]] Tone frame_tone() const override { return spec_.danger ? Tone::Error : Tone::Accent; }

 private:
  Outcome finish(bool yes);

  ConfirmSpec spec_;
  std::function<void(bool)> done_;
};

}  // namespace srf_viz::core
