#include "srf_viz/core/presentation/dialogs/busy_dialog_model.hpp"

namespace srf_viz::core {

std::string BusyDialogModel::spinner() const {
  static constexpr const char* kSpin[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
  return kSpin[frame_ % 10];
}

}  // namespace srf_viz::core
