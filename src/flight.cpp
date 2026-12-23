#include "flight.hpp"

#include <stdexcept>
#include <utility>

Flight::Flight(Route route)
    : route_(std::move(route)) {
    if (route_.destination.find_first_not_of(" \t\r\n") == std::string::npos
        || route_.distance <= 0) {
        throw std::invalid_argument("Invalid route");
    }
}

const Route& Flight::route() const {
    return route_;
}

long long Flight::weekly_distance() const {
    return 1LL * route_.distance * departures();
}

RegularFlight::RegularFlight(Route route, int departures)
    : Flight(std::move(route)),
      departures_(departures) {
    if (departures <= 0) {
        throw std::invalid_argument("Invalid departure count");
    }
}

std::string RegularFlight::type() const {
    return "Regular";
}

int RegularFlight::departures() const {
    return departures_;
}

std::string CharterFlight::type() const {
    return "Charter";
}

int CharterFlight::departures() const {
    return 1;
}
