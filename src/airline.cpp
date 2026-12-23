#include "airline.hpp"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace {

void check_name(const std::string& name) {
    if (name.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Empty name");
    }
}

using FlightEntry = std::map<int, FlightPtr>::value_type;

} // namespace

Commands::Commands(Airline& airline)
    : airline_(airline) {}

void Commands::add_aircraft(int id, std::string model) {
    check_name(model);
    if (id <= 0 || !airline_.aircraft.emplace(id, std::move(model)).second) {
        throw std::invalid_argument("Invalid or duplicate ID");
    }
}

void Commands::update_aircraft(int id, std::string model) {
    check_name(model);
    airline_.aircraft.at(id) = std::move(model);
}

void Commands::remove_aircraft(int id) {
    if (std::ranges::any_of(airline_.flights, [id](const FlightEntry& entry) {
        return entry.second->route().aircraft_id == id;
    })) {
        throw std::logic_error("Aircraft in use");
    }

    if (!airline_.aircraft.erase(id)) {
        throw std::out_of_range("Unknown ID");
    }
}

void Commands::add_pilot(int id, std::string name) {
    check_name(name);

    if (id <= 0 || !airline_.pilots.emplace(id, std::move(name)).second) {
        throw std::invalid_argument("Invalid or duplicate ID");
    }
}

void Commands::update_pilot(int id, std::string name) {
    check_name(name);
    airline_.pilots.at(id) = std::move(name);
}

void Commands::remove_pilot(int id) {
    if (std::ranges::any_of(airline_.flights, [id](const FlightEntry& entry) {
        return entry.second->route().pilot_id == id;
    })) {
        throw std::logic_error("Pilot in use");
    }

    if (!airline_.pilots.erase(id)) {
        throw std::out_of_range("Unknown ID");
    }
}

void Commands::check_flight(const FlightPtr& flight) const {
    if (!flight || !airline_.aircraft.contains(flight->route().aircraft_id)
        || !airline_.pilots.contains(flight->route().pilot_id)) {
        throw std::invalid_argument("Invalid flight, aircraft or pilot");
    }
}

void Commands::add_flight(int id, FlightPtr flight) {
    check_flight(flight);

    if (id <= 0 || !airline_.flights.emplace(id, std::move(flight)).second) {
        throw std::invalid_argument("Invalid or duplicate ID");
    }
}

void Commands::update_flight(int id, FlightPtr flight) {
    check_flight(flight);
    airline_.flights.at(id) = std::move(flight);
}

void Commands::remove_flight(int id) {
    if (!airline_.flights.erase(id)) {
        throw std::out_of_range("Unknown ID");
    }
}

void Commands::remove_if(const Criterion& criterion) {
    std::erase_if(airline_.flights, [&](const FlightEntry& entry) {
        return criterion.matches(*entry.second);
    });
}

Queries::Queries(const Airline& airline)
    : airline_(airline) {}

const Airline& Queries::data() const {
    return airline_;
}

Selection Queries::select(const Criterion& criterion) const {
    Selection result;

    std::ranges::copy_if(airline_.flights, std::back_inserter(result),
        [&](const FlightEntry& entry) {
            return criterion.matches(*entry.second);
        });

    return result;
}

std::size_t Queries::count(const Criterion& criterion) const {
    return std::ranges::count_if(airline_.flights, [&](const FlightEntry& entry) {
        return criterion.matches(*entry.second);
    });
}

double Queries::average_distance() const {
    const auto& flights = airline_.flights;

    double sum = std::accumulate(flights.begin(), flights.end(), 0.0,
        [](double total, const FlightEntry& entry) {
            return total + entry.second->route().distance;
        });

    return flights.empty() ? 0.0 : sum / flights.size();
}

Selection Queries::top(std::size_t n) const {
    const auto& flights = airline_.flights;
    Selection result(flights.begin(), flights.end());
    n = std::min(n, result.size());

    std::partial_sort(result.begin(), result.begin() + n, result.end(),
        [](const Selection::value_type& a, const Selection::value_type& b) {
            int left = a.second->route().distance;
            int right = b.second->route().distance;
            return left == right ? a.first < b.first : left > right;
        });
        
    result.resize(n);
    return result;
}
