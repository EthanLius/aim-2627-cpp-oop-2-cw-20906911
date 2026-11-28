#include "warehouse/domain.hpp"

#include <cctype>
#include <stdexcept>

namespace warehouse {

void Inventory::add_station(const std::string& station_id, int stock) {
    if (station_id.empty() ||
        std::isspace(static_cast<unsigned char>(station_id.front())) ||
        std::isspace(static_cast<unsigned char>(station_id.back()))) {
        throw std::invalid_argument("Invalid station ID");
    }
    if (stock < 0) {
        throw std::invalid_argument("Initial stock cannot be negative");
    }
    if (stations_.count(station_id) != 0) {
        throw std::invalid_argument("Station ID already registered");
    }

    stations_.emplace(station_id, PickStation{station_id, stock, RobotState::idle, {}});
}

std::optional<PickStation> Inventory::station(
    const std::string& station_id) const {
    const auto it = stations_.find(station_id);
    if (it == stations_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<PickStation> Inventory::stations() const {
    std::vector<PickStation> result;
    result.reserve(stations_.size());
    for (const auto& entry : stations_) {
        result.push_back(entry.second);
    }
    return result;
}

std::vector<PickStation> Inventory::available_for(const Order& order) const {
    const auto valid_field = [](const std::string& value) {
        return !value.empty() &&
               !std::isspace(static_cast<unsigned char>(value.front())) &&
               !std::isspace(static_cast<unsigned char>(value.back()));
    };
    if (order.quantity <= 0 || !valid_field(order.id) || !valid_field(order.sku)) {
        return {};
    }

    std::vector<PickStation> candidates;
    for (const auto& entry : stations_) {
        const auto& station = entry.second;
        if (station.robot_state == RobotState::idle && station.stock >= order.quantity) {
            candidates.push_back(station);
        }
    }
    return candidates;
}

bool Inventory::reserve(const Order& order, const std::string& station_id) {
    const auto valid_field = [](const std::string& value) {
        return !value.empty() &&
               !std::isspace(static_cast<unsigned char>(value.front())) &&
               !std::isspace(static_cast<unsigned char>(value.back()));
    };
    if (order.quantity <= 0 || !valid_field(order.id) || !valid_field(order.sku)) {
        return false;
    }

    const auto it = stations_.find(station_id);
    if (it == stations_.end()) {
        return false;
    }
    auto& station = it->second;
    if (station.robot_state != RobotState::idle || station.stock < order.quantity) {
        return false;
    }

    station.current_order_id = order.id;
    station.stock -= order.quantity;
    station.robot_state = RobotState::busy;
    return true;
}

bool Inventory::finish(const std::string& station_id,
                       const std::string& order_id) {
    const auto it = stations_.find(station_id);
    if (it == stations_.end()) {
        return false;
    }
    auto& station = it->second;
    if (station.robot_state != RobotState::busy || station.current_order_id != order_id) {
        return false;
    }

    station.current_order_id.clear();
    station.robot_state = RobotState::idle;
    return true;
}

}  // namespace warehouse
