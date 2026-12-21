#pragma once

#include <QDialog>

#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "srf_viz/qt/viz_model.hpp"

class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QTimer;

namespace srf_viz::qt {

// 토픽 창 (웹 토픽 모달): kind · source · qos · subscribed · rate · received 와 마지막 메시지 (멈춤 · 복사).
// 받는 중일 때만 이 창이 그 토픽을 따로 받아 to_json 으로 글을 만든다 (0.1 초에 한 번까지).
class TopicDialog final : public QDialog {
  Q_OBJECT

 public:
  TopicDialog(VizModel& model, std::string topic, QWidget* parent = nullptr);
  ~TopicDialog() override;

  [[nodiscard]] const std::string& topic() const { return topic_; }

 signals:
  void subscribed_changed(QString topic, bool on);  // 창의 subscribed 체크 (창 밖 표 · 기억을 고친다)
  void message(QString text);                       // 상태줄 알림 (복사했다 등)

 private:
  struct Echo {
    std::mutex mutex;
    std::optional<std::string> json;
    double sampled = 0.0;
  };

  void refresh();
  void watch(bool on);
  [[nodiscard]] std::optional<VizModel::TopicRow> row() const;

  VizModel& model_;
  std::string topic_;
  QLabel* info_ = nullptr;
  QCheckBox* subscribed_ = nullptr;
  QCheckBox* pause_ = nullptr;
  QPlainTextEdit* echo_ = nullptr;
  QTimer* timer_ = nullptr;
  std::shared_ptr<Echo> latest_;
  std::shared_ptr<srf_engine::detail::SubscriptionBase> subscription_;
  bool decodable_ = true;
};

}  // namespace srf_viz::qt
