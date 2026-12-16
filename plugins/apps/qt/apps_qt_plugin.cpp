#include "apps_qt_plugin.hpp"

#include <QBrush>
#include <QColor>
#include <QHeaderView>
#include <QLabel>
#include <QScrollBar>
#include <QSplitter>
#include <QTextBrowser>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include <chrono>

#include "apps_view.hpp"
#include "srf_viz/qt/viz_model.hpp"

namespace srf_viz::qt {

namespace {

QString q(const std::string& text) { return QString::fromStdString(text); }

// 흐려짐: 글자색을 배경 쪽으로 (QTreeWidget 줄마다 투명도를 줄 수 없다)
QColor faded(const QColor& color, double fade) {
  const QColor background("#121821");
  return QColor::fromRgbF(background.redF() + (color.redF() - background.redF()) * fade,
                          background.greenF() + (color.greenF() - background.greenF()) * fade,
                          background.blueF() + (color.blueF() - background.blueF()) * fade);
}

QString join(const std::vector<std::string>& items) {
  QStringList out;
  for (const auto& item : items) out << q(item);
  return out.join(", ");
}

}  // namespace

AppsPlugin::AppsPlugin() : VizPlugin({"apps", "Apps", "1.0", {"srf/apps"}}) {}

AppsPlugin::~AppsPlugin() { shutdown(); }

void AppsPlugin::initialize(VizHost& host) {
  if (active_) return;
  view_ = std::make_unique<AppsView>(host.model().node());

  auto* page = new QWidget();
  auto* layout = new QVBoxLayout(page);
  layout->setContentsMargins(8, 8, 8, 8);
  layout->setSpacing(6);
  summary_ = new QLabel(page);
  summary_->setStyleSheet("color: #8e9bb0;");
  auto* splitter = new QSplitter(Qt::Horizontal, page);
  tree_ = new QTreeWidget(splitter);
  tree_->setColumnCount(6);
  tree_->setHeaderLabels({"App · 연결", "마지막 수신 · rtt", "↑ 보냄 ↓ 받음", "1 분 (rtt · 속도)", "큐", "버림"});
  tree_->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
  tree_->setUniformRowHeights(true);
  tree_->setRootIsDecorated(false);
  tree_->setStyleSheet("QTreeWidget { font-family: monospace; }");
  detail_ = new QTextBrowser(splitter);
  detail_->hide();
  splitter->setStretchFactor(0, 3);
  splitter->setStretchFactor(1, 2);
  layout->addWidget(summary_);
  layout->addWidget(splitter, 1);
  connect(tree_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {
    const std::string id = item->data(0, Qt::UserRole).toString().toStdString();
    if (id.empty()) return;
    selected_ = selected_ == id ? std::string() : id;  // 같은 App 을 다시 누르면 닫는다
    detail_->setVisible(!selected_.empty());
    if (!selected_.empty()) {
      detail_->setHtml("<span style='color:#8e9bb0'>불러오는 중…</span>");
      fetch_detail();
    }
    refresh();
  });
  host.add_tab(page, "Apps");

  timer_ = new QTimer(this);
  connect(timer_, &QTimer::timeout, this, &AppsPlugin::refresh);
  timer_->start(1000);
  active_ = true;
  refresh();
}

void AppsPlugin::shutdown() {
  if (!active_) return;
  active_ = false;
  if (timer_ != nullptr) timer_->stop();
  if (pending_.valid()) pending_.wait();  // 부르는 중이던 것이 끝나야 view_ 를 지운다 (RPC 시간 제한까지)
  view_.reset();
}

void AppsPlugin::fetch_detail() {
  if (pending_.valid() || selected_.empty()) return;  // 이미 부르는 중이면 다음 차례에
  detail_age_ms_ = 0;
  pending_ = std::async(std::launch::async, [view = view_.get(), id = selected_] { return view->detail(id); });
}

void AppsPlugin::refresh() {
  if (!active_ || view_ == nullptr) return;
  if (pending_.valid() && pending_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
    const AppDetail detail = pending_.get();
    if (!selected_.empty()) show_detail(detail);
  }
  if (!selected_.empty() && (detail_age_ms_ += 1000) >= 5000) fetch_detail();  // 펼친 동안 5 초마다

  const auto cards = view_->snapshot();
  int stale = 0;
  for (const auto& card : cards) stale += card.stale ? 1 : 0;
  summary_->setText(cards.empty() ? "srf/apps 를 아직 못 들었다 (2 초마다 온다 · 옛 srf-engine 은 내지 않는다)"
                                  : QString("App %1개%2 · 2 초마다 srf/apps · 5 초 안 들리면 멈춤 · 60 초에 사라짐 · 누르면 토픽 · 서비스")
                                        .arg(cards.size())
                                        .arg(stale ? QString(" · 안 들림 %1").arg(stale) : QString()));
  const int scroll = tree_->verticalScrollBar()->value();  // 1 초마다 다시 그려도 보던 자리 그대로
  tree_->setUpdatesEnabled(false);
  tree_->clear();
  const QColor text("#d7e0ec"), muted("#8e9bb0"), bad("#ff6b6b"), accent("#54d18c");
  for (const auto& card : cards) {
    auto* item = new QTreeWidgetItem(tree_);
    item->setData(0, Qt::UserRole, q(card.id));
    item->setText(0, QString("%1 %2").arg(card.stale ? "○" : "●", q(app_label(card.app, card.id))));
    const QString heard = card.age_sec < 1.0 ? "방금" : QString("%1초 전").arg(card.age_sec, 0, 'f', card.age_sec < 10 ? 1 : 0);
    item->setText(1, heard);
    QStringList meta;
    meta << (card.listen ? QString("받음 :%1").arg(card.listen) : QString("받지 않음"));
    if (!card.servers.empty()) meta << "붙는 곳 " + join(card.servers);
    meta << (card.token ? "토큰" : "토큰 없음") << QString("v%1").arg(card.protocol);
    item->setText(2, meta.join(" · "));
    item->setFirstColumnSpanned(false);
    QFont bold = item->font(0);
    bold.setBold(true);
    item->setFont(0, bold);
    for (int column = 0; column < 6; ++column) item->setForeground(column, QBrush(faded(column == 0 ? text : muted, card.fade)));
    if (!card.stale) item->setForeground(0, QBrush(faded(accent, 1.0)));
    if (card.stale) item->setForeground(1, QBrush(faded(bad, card.fade)));
    if (card.id == selected_) item->setSelected(true);
    for (const auto& link : card.links) {
      auto* child = new QTreeWidgetItem(item);
      child->setData(0, Qt::UserRole, q(card.id));
      child->setText(0, QString("   %1 %2").arg(link.dir == "out" ? "→" : "←", q(app_label(link.app, link.id))));
      child->setText(1, q(rtt_text(link.rtt_ms)));
      child->setText(2, QString("↑%1/s ↓%2/s").arg(q(human_bytes(link.tx_rate)), q(human_bytes(link.rx_rate))));
      child->setText(3, q(spark(link.rtt_history) + "  " + spark(link.rate_history)));
      child->setText(4, QString("%1 (%2)").arg(link.queued).arg(q(human_bytes(link.queued_bytes))));
      child->setText(5, QString::number(link.dropped));
      for (int column = 0; column < 6; ++column) child->setForeground(column, QBrush(faded(column == 0 ? text : muted, card.fade)));
      if (link.rtt_ms >= 100.0) child->setForeground(1, QBrush(faded(bad, card.fade)));
      if (link.dropping) child->setForeground(5, QBrush(faded(bad, card.fade)));
    }
    if (card.links.empty()) {
      auto* none = new QTreeWidgetItem(item);
      none->setText(0, "   연결 없음");
      none->setForeground(0, QBrush(faded(muted, card.fade)));
    }
    item->setExpanded(true);
  }
  tree_->verticalScrollBar()->setValue(scroll);
  tree_->setUpdatesEnabled(true);
}

void AppsPlugin::show_detail(const AppDetail& detail) {
  if (!detail.error.empty()) {
    detail_->setHtml(QString("<span style='color:#ff6b6b'>%1</span>").arg(q(detail.error).toHtmlEscaped()));
    return;
  }
  QString html;
  const auto section = [&](const QString& title, const std::vector<std::string>& items,
                           const std::map<std::string, std::vector<std::string>>& shared) {
    html += QString("<h4 style='color:#8e9bb0'>%1 (%2)</h4><div style='font-family:monospace'>").arg(title).arg(items.size());
    for (const auto& name : items) {
      const auto found = shared.find(name);
      if (found == shared.end()) {
        html += q(name).toHtmlEscaped() + "<br>";
      } else {
        html += QString("<span style='color:#ffb36b'>! %1 — %2 도</span><br>").arg(q(name).toHtmlEscaped(), join(found->second).toHtmlEscaped());
      }
    }
    html += "</div>";
  };
  section("내는 토픽", detail.publishes, detail.shared_topics);
  section("구독", detail.subscribes, {});
  section("서비스", detail.services, detail.shared_services);
  const int scroll = detail_->verticalScrollBar()->value();
  detail_->setHtml(html);
  detail_->verticalScrollBar()->setValue(scroll);  // 5 초마다 다시 그려도 읽던 자리 그대로
}

}  // namespace srf_viz::qt
