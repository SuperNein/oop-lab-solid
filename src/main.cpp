#include "airline.hpp"

#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {

std::string read_text(const std::string& prompt) {
    std::cout << prompt << ": ";
    std::string value;

    if (!std::getline(std::cin, value)) {
        throw std::runtime_error("End of input");
    }

    if (value.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Empty input");
    }

    return value;
}

int read_number(const std::string& prompt) {
    std::istringstream input(read_text(prompt));

    int value;
    char extra;

    if (!(input >> value) || value < 0 || input >> extra) {
        throw std::invalid_argument("Invalid number");
    }

    return value;
}

using FlightOptions = std::vector<std::pair<std::string, std::function<FlightPtr()>>>;
using CriterionPtr = std::unique_ptr<Criterion>;
using Criteria = std::vector<std::pair<std::string, std::function<CriterionPtr()>>>;

std::size_t read_choice(std::size_t size) {
    std::size_t index = read_number("Choice");

    if (index == 0 || index > size) {
        throw std::invalid_argument("Invalid choice");
    }

    return index - 1;
}

FlightPtr choose(const FlightOptions& types) {
    for (std::size_t i = 0; i < types.size(); ++i) {
        std::cout << i + 1 << ". " << types[i].first << '\n';
    }

    return types[read_choice(types.size())].second();
}

CriterionPtr choose(const Criteria& criteria) {
    for (std::size_t i = 0; i < criteria.size(); ++i) {
        std::cout << i + 1 << ". " << criteria[i].first << '\n';
    }

    return criteria[read_choice(criteria.size())].second();
}

Route read_route() {
    return {read_text("Destination"), read_number("Distance (km)"),
            read_number("Aircraft ID"), read_number("Pilot ID")};
}

void print(int id, const std::string& name) {
    std::cout << id << " | " << name << '\n';
}

void print(int id, const FlightPtr& flight) {
    const auto& route = flight->route();

    std::cout << id << " | " << flight->type() << " | " << route.destination
              << " | " << route.distance << " km | Aircraft " << route.aircraft_id
              << " | Pilot " << route.pilot_id << " | Departures: " << flight->departures()
              << " | " << flight->weekly_distance() << " km/week\n";
}

void print_all(const Selection& flights) {
    for (const auto& [id, flight] : flights) {
        print(id, flight);
    }

    std::cout << "Records: " << flights.size() << '\n';
}

void edit(int table, const Airline& data, Commands& commands, const FlightOptions& types) {
    std::cout << "1. List  2. Find  3. Add  4. Update  5. Remove\n";
    int action = read_number("Action");

    if (action < 1 || action > 5) {
        throw std::invalid_argument("Invalid action");
    }

    int id = action == 1 ? 0 : read_number("ID");

    if (table == 3) {
        switch (action) {
            case 1:
                for (const auto& [key, flight] : data.flights) {
                    print(key, flight);
                }

                std::cout << "Records: " << data.flights.size() << '\n';
                return;
            case 2:
                print(id, data.flights.at(id));
                return;
            case 3:
                commands.add_flight(id, choose(types));
                break;
            case 4:
                commands.update_flight(id, choose(types));
                break;
            case 5:
                commands.remove_flight(id);
                break;
        }
    } else {
        const auto& records = table == 1 ? data.aircraft : data.pilots;

        switch (action) {
            case 1:
                for (const auto& [key, name] : records) {
                    print(key, name);
                }
                
                std::cout << "Records: " << records.size() << '\n';
                return;
            case 2:
                print(id, records.at(id));
                return;
            case 3:
                if (table == 1) {
                    commands.add_aircraft(id, read_text("Model"));
                } else {
                    commands.add_pilot(id, read_text("Name"));
                }
                break;
            case 4:
                if (table == 1) {
                    commands.update_aircraft(id, read_text("Model"));
                } else {
                    commands.update_pilot(id, read_text("Name"));
                }
                break;
            case 5:
                if (table == 1) {
                    commands.remove_aircraft(id);
                } else {
                    commands.remove_pilot(id);
                }
                break;
        }
    }
    std::cout << "OK\n";
}

void menu(Commands& commands, const Queries& queries,
          const FlightOptions& types,
          const Criteria& criteria) {
    const auto& data = queries.data();
    while (std::cin) {
        try {
            std::cout << "\n1. Aircraft  2. Pilots  3. Flights\n"
                      << "4. Select flights  5. Count flights  6. Average distance\n"
                      << "7. Top N by distance  8. Remove by criterion  0. Exit\n";

            int choice = read_number("Choice");

            switch (choice) {
                case 0:
                    return;
                case 1:
                case 2:
                case 3:
                    edit(choice, data, commands, types);
                    break;
                case 4:
                    print_all(queries.select(*choose(criteria)));
                    break;
                case 5: {
                    auto count = queries.count(*choose(criteria));
                    std::cout << "Count: " << count << '\n';
                    break;
                }
                case 6:
                    std::cout << "Average: " << queries.average_distance() << " km\n";
                    break;
                case 7:
                    print_all(queries.top(read_number("N")));
                    break;
                case 8: {
                    auto criterion = choose(criteria);
                    auto count = queries.count(*criterion);

                    commands.remove_if(*criterion);
                    std::cout << "Removed: " << count << '\n';
                    
                    break;
                }
                default:
                    std::cout << "Invalid choice\n";
            }
        } catch (const std::out_of_range&) {
            std::cout << "Unknown ID\n";
        } catch (const std::exception& error) {
            if (std::cin) {
                std::cout << error.what() << '\n';
            }
        }
    }
}

} // namespace

int main() {
    Airline airline;
    Commands commands(airline);
    Queries queries(airline);

    FlightOptions types{
        {"Regular", [] {
            auto route = read_route();
            return std::make_shared<RegularFlight>(route, read_number("Departures per week"));
        }},
        {"Charter", [] { return std::make_shared<CharterFlight>(read_route()); }}
    };

    Criteria criteria{
        {"Distance", [] { return std::make_unique<DistanceCriterion>(read_number("Minimum km")); }},
        {"Destination", [] { return std::make_unique<DestinationCriterion>(read_text("City")); }}
    };

    menu(commands, queries, types, criteria);
}
