#pragma once

#include "criterion.hpp"

#include <map>
#include <memory>
#include <vector>

using FlightPtr = std::shared_ptr<const Flight>;
using Selection = std::vector<std::pair<int, FlightPtr>>;

struct Airline {
    std::map<int, std::string> aircraft;
    std::map<int, std::string> pilots;
    std::map<int, FlightPtr> flights;
};

class Commands {
public:
    explicit Commands(Airline& airline);

    void add_aircraft(int id, std::string model);
    void update_aircraft(int id, std::string model);
    void remove_aircraft(int id);

    void add_pilot(int id, std::string name);
    void update_pilot(int id, std::string name);
    void remove_pilot(int id);

    void add_flight(int id, FlightPtr flight);
    void update_flight(int id, FlightPtr flight);
    void remove_flight(int id);
    void remove_if(const Criterion& criterion);

private:
    void check_flight(const FlightPtr& flight) const;

    Airline& airline_;
};

class Queries {
public:
    explicit Queries(const Airline& airline);

    const Airline& data() const;
    Selection select(const Criterion& criterion) const;
    std::size_t count(const Criterion& criterion) const;
    double average_distance() const;
    Selection top(std::size_t n) const;

private:
    const Airline& airline_;
};
