#include "dispatch/scheduler.hpp"

#include <stdexcept>

namespace dispatch {

Scheduler::Scheduler(warehouse::Inventory& inventory,
                     std::unique_ptr<DispatchPolicy> policy,
                     audit::Trace& trace)
    : inventory_(inventory), policy_(std::move(policy)), trace_(trace) {
    if (!policy_) {
        throw std::invalid_argument("dispatch policy cannot be null");
    }
}

DispatchDecision Scheduler::submit(const warehouse::Order& order) {
    const auto candidates = inventory_.available_for(order);
    if (candidates.empty()) {
        return {false, order.id, {}, "No eligible station for this order"};
    }

    const auto selected = policy_->select(order, candidates);
    if (!selected) {
        return {false, order.id, {}, "Policy selected no station"};
    }
    if (!inventory_.reserve(order, *selected)) {
        return {false, order.id, {}, "Could not reserve the selected station"};
    }

    trace_.append("DISPATCH " + order.id + " " + *selected);
    return {true, order.id, *selected, {}};
}

std::vector<DispatchDecision> Scheduler::submit_all(
    const std::vector<warehouse::Order>& orders) {
    std::vector<DispatchDecision> decisions;
    decisions.reserve(orders.size());
    for (const auto& order : orders) {
        decisions.push_back(submit(order));
    }
    return decisions;
}

bool Scheduler::complete(const std::string& station_id,
                         const std::string& order_id,
                         std::string& failure_reason) {
    if (!inventory_.finish(station_id, order_id)) {
        failure_reason = "No matching active order at the specified station";
        return false;
    }

    trace_.append("COMPLETE " + order_id + " " + station_id);
    failure_reason.clear();
    return true;
}

const warehouse::Inventory& Scheduler::inventory() const {
    return inventory_;
}

const audit::Trace& Scheduler::trace() const {
    return trace_;
}

}  // namespace dispatch
