#pragma once

#include <string>

struct Route {
    std::string destination;
    int distance{};
    int aircraft_id{};
    int pilot_id{};
};

class Flight {
public:
    explicit Flight(Route route);
    virtual ~Flight() = default;

    const Route& route() const;
    virtual std::string type() const = 0;
    virtual int departures() const = 0;
    long long weekly_distance() const;

private:
    Route route_;
};

class RegularFlight : public Flight {
public:
    RegularFlight(Route route, int departures);

    std::string type() const override;
    int departures() const override;

private:
    int departures_{};
};

class CharterFlight : public Flight {
public:
    using Flight::Flight;

    std::string type() const override;
    int departures() const override;
};
