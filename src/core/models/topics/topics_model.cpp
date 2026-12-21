#include "srf_viz/core/models/topics/topics_model.hpp"

#include "srf_viz/core/store.hpp"

namespace srf_viz::core {

TopicsModel::TopicsModel(Store& store) : store_(store), catalog_(store.context()) { catalog_.refresh(); }

TopicsModel::~TopicsModel() {
  if (probe_) probe_->stop();  // 사라지는 중에는 changed 를 내지 않는다
  for (auto& [name, probe] : subscribed_) probe->stop();
}

bool TopicsModel::toggle_subscribed(const std::string& name) {
  if (const auto found = subscribed_.find(name); found != subscribed_.end()) {
    found->second->stop();
    subscribed_.erase(found);
    return false;
  }
  const TopicEntry* entry = catalog_.find(name);
  if (entry == nullptr) return false;
  subscribed_.emplace(name, TopicProbe::open(store_.context(), store_.dispatcher(), store_.robots(), entry->name, entry->type));
  return true;
}

std::optional<double> TopicsModel::hz(const std::string& name) const {
  if (const auto found = subscribed_.find(name); found != subscribed_.end()) return found->second->hz();
  if (probe_ && probe_->name() == name) return probe_->hz();
  if (const SlotBase* slot = store_.find(name)) return slot->hz();
  return std::nullopt;
}

void TopicsModel::watch(const std::string& name) {
  if (name == watching()) return;
  const TopicEntry* entry = catalog_.find(name);
  if (entry == nullptr) return;
  unwatch();
  probe_ = TopicProbe::open(store_.context(), store_.dispatcher(), store_.robots(), entry->name, entry->type);
  probe_changed_ = probe_->changed.connect([this] { changed.emit(); });
  changed.emit();
}

void TopicsModel::unwatch() {
  if (!probe_) return;
  probe_changed_.disconnect();
  probe_->stop();
  probe_.reset();
  changed.emit();
}

}  // namespace srf_viz::core
