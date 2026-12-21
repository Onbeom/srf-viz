#include "srf_viz/qt/topic_dialog.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>

#include <chrono>

#include "srf_engine/net/topic_codec.hpp"
#include "srf_viz/qt/topic_echo.hpp"

namespace srf_viz::qt {

namespace {

double now_sec() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

}  // namespace

TopicDialog::TopicDialog(VizModel& model, std::string topic, QWidget* parent)
    : QDialog(parent), model_(model), topic_(std::move(topic)), latest_(std::make_shared<Echo>()) {
  setWindowTitle(QString::fromStdString(topic_));
  setAttribute(Qt::WA_DeleteOnClose);
  resize(560, 620);
  auto* layout = new QVBoxLayout(this);
  auto* name = new QLabel(QString::fromStdString(topic_), this);
  name->setObjectName("Title");
  name->setTextInteractionFlags(Qt::TextSelectableByMouse);
  layout->addWidget(name);
  info_ = new QLabel(this);
  info_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  layout->addWidget(info_);
  subscribed_ = new QCheckBox("subscribed", this);
  layout->addWidget(subscribed_);
  connect(subscribed_, &QCheckBox::toggled, this, [this](bool on) {
    model_.set_topic_subscribed(topic_, on);
    emit subscribed_changed(QString::fromStdString(topic_), on);
    refresh();
  });

  auto* head = new QHBoxLayout();
  head->addWidget(new QLabel("마지막 메시지 · ", this));
  pause_ = new QCheckBox("멈춤", this);
  head->addWidget(pause_);
  auto* copy = new QPushButton("복사", this);
  copy->setToolTip("마지막 메시지 전체를 복사 (화면에서 잘린 뒷부분까지)");
  head->addWidget(copy);
  head->addStretch(1);
  layout->addLayout(head);
  connect(copy, &QPushButton::clicked, this, [this] {
    std::optional<std::string> json;
    {
      std::lock_guard<std::mutex> lock(latest_->mutex);
      json = latest_->json;
    }
    QApplication::clipboard()->setText(QString::fromStdString(echo_text(json, decodable_, kEchoNoLimit)));
    emit message(QString("%1 메시지를 복사했다").arg(QString::fromStdString(topic_)));
  });

  echo_ = new QPlainTextEdit(this);
  echo_->setReadOnly(true);
  echo_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  echo_->setObjectName("topicEcho");
  layout->addWidget(echo_, 1);

  timer_ = new QTimer(this);
  connect(timer_, &QTimer::timeout, this, &TopicDialog::refresh);
  timer_->start(500);
  refresh();
}

TopicDialog::~TopicDialog() {
  watch(false);
}

std::optional<VizModel::TopicRow> TopicDialog::row() const {
  for (auto& row : model_.topic_rows()) {
    if (row.topic == topic_) return row;
  }
  return std::nullopt;
}

// 받는 중이면 이 창도 받는다 (웹: 구독한 토픽만 브라우저에 온다 — 꺼 두면 "아직 받은 메시지 없음")
void TopicDialog::watch(bool on) {
  if (!on) {
    if (subscription_) {
      subscription_->cancel();
      subscription_.reset();
    }
    return;
  }
  if (subscription_) return;
  const auto current = row();
  const auto* codec = current ? srf_engine::net::find_topic_type(current->type) : nullptr;
  decodable_ = codec != nullptr && codec->to_json != nullptr;
  if (!decodable_) return;
  subscription_ = codec->subscribe(
      model_.node().context().topics(), topic_,
      [echo = latest_, codec, &model = model_](const void* message) {
        if (!model.from_focus()) return;  // 웹 모달처럼 보는 로봇의 것만
        const double now = now_sec();
        std::lock_guard<std::mutex> lock(echo->mutex);
        if (now - echo->sampled < 0.1) return;  // 빠르고 큰 토픽에서도 가볍게
        echo->sampled = now;
        std::string json;
        codec->to_json(json, message);
        echo->json = std::move(json);
      },
      current->latched ? srf_engine::QOS_LATCHED : srf_engine::QOS_DEFAULT);
}

void TopicDialog::refresh() {
  const auto current = row();
  if (!current) {  // 목록에서 사라졌다 (웹도 닫는다)
    close();
    return;
  }
  watch(current->subscribed);
  {
    const QSignalBlocker blocker(subscribed_);
    subscribed_->setChecked(current->subscribed);
  }
  info_->setText(QString("kind\t%1\nsource\t%2\nqos\t%3\nsubscribed\t%4\nrate\t%5\nreceived\t%6")
                     .arg(QString::fromStdString(current->type), current->core ? "core" : "App (붙은 App 이 낸다)",
                          current->latched ? "latched" : "default", current->subscribed ? "on" : "off",
                          current->count > 1 && current->hz > 0.0 ? QString("%1 Hz").arg(current->hz, 0, 'f', 1) : "-")
                     .arg(current->count));
  if (pause_->isChecked()) return;
  std::optional<std::string> json;
  {
    std::lock_guard<std::mutex> lock(latest_->mutex);
    json = latest_->json;
  }
  const QString text = QString::fromStdString(echo_text(json, decodable_));
  if (text != echo_->toPlainText()) {
    const int scroll = echo_->verticalScrollBar()->value();
    echo_->setPlainText(text);
    echo_->verticalScrollBar()->setValue(scroll);
  }
}

}  // namespace srf_viz::qt
