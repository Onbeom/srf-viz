#include "srf_viz/core/bus.hpp"

namespace srf_viz::core {

Bus::Bus(srf_engine::Context& context, Dispatcher& dispatcher, Robots& robots, std::size_t threads, const std::string& node_name)
    : context_(context), dispatcher_(dispatcher), robots_(robots), node_(context, node_name), worker_(threads) {}

Bus::~Bus() = default;

}  // namespace srf_viz::core
