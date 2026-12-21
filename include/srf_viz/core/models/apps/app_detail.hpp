#pragma once
// App 하나의 상세 (값): srf/apps/<id> 로 받은 내는 토픽 · 구독 · 서비스 + 다른 App 과 겹치는 것 (같은 토픽을 둘이 내면 섞인다).
// compose() 가 보이는 App 모두의 답 (AppInterfaces) 으로 겹침을 센다 — 화면 셋이 같은 규칙.
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace srf_viz::core {

// srf/apps/<id> 답 하나
struct AppInterfaces {
  std::string label;  // AppCard::label 과 같은 꼴
  std::vector<std::string> publishes, subscribes, services;
  // JSON {app, publishes[], subscribes[], services[]} → 값. JSON 이 아니면 nullopt
  [[nodiscard]] static std::optional<AppInterfaces> parse(const std::string& id, std::string_view json);
};

struct AppDetail {
  std::string id;
  std::string error;  // 비어 있지 않으면 못 받았다
  std::vector<std::string> publishes, subscribes, services;
  // 다른 App 도 같이 내는 것 → 그 App 들 (label)
  std::map<std::string, std::vector<std::string>> shared_topics, shared_services;

  // replies = App id → 답 (받은 것만). id 의 답이 없으면 error (call_error 가 있으면 그것)
  [[nodiscard]] static AppDetail compose(const std::string& id, const std::map<std::string, AppInterfaces>& replies,
                                         const std::string& call_error = {});
};

}  // namespace srf_viz::core
