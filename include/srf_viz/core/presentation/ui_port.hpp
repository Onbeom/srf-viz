#pragma once
// 창 띄우기 입구의 약속 (Port): 화면마다의 Ui (tui::Ui · qt::Ui) 가 구현한다. core 모델은 이것만 알고 창을 띄운다.
//   처리 중 창 (busy · run) 은 손잡이 타입이 화면마다 달라 Ui 에만 있다.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "srf_viz/core/tone.hpp"
#include "srf_viz/core/ui_spec.hpp"

namespace srf_viz::core {

class UiPort {
 public:
  virtual ~UiPort() = default;

  virtual void confirm(ConfirmSpec spec, std::function<void(bool)> done) = 0;
  virtual void input(InputSpec spec, std::function<void(std::optional<std::string>)> done) = 0;
  virtual void select(std::string title, std::vector<std::string> options, std::function<void(std::optional<std::size_t>)> done,
                      std::size_t initial = 0) = 0;
  // 여러 개 고르기 (고른 번호들 · 취소면 nullopt)
  virtual void choose_many(std::string title, std::vector<std::string> options, std::vector<bool> checked,
                           std::function<void(std::optional<std::vector<std::size_t>>)> done) = 0;
  virtual void form(FormSpec spec, std::function<void(std::optional<FormValues>)> done) = 0;
  virtual void pager(std::string title, std::string text) = 0;
  virtual void toast(std::string text, Tone tone = Tone::Info) = 0;
};

}  // namespace srf_viz::core
