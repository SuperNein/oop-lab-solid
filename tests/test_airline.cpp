#include "airline.hpp"

#include <gtest/gtest.h>
#include <stdexcept>

class AirlineTest : public testing::Test {
protected:
    Airline airline;
    Commands commands{airline};
    Queries queries{airline};
    Route route{"New York", 2500, 1, 2};

    void SetUp() override {
        commands.add_aircraft(1, "A320");
        commands.add_pilot(2, "Petrov");
    }

    void add_flights() {
        commands.add_flight(1, std::make_shared<RegularFlight>(route, 3));
        commands.add_flight(2, std::make_shared<CharterFlight>(Route{"Omsk", 501, 1, 2}));
    }
};

TEST_F(AirlineTest, WeeklyDistance) {
    add_flights();
    EXPECT_EQ(queries.data().flights.at(1)->weekly_distance(), 7500);
    EXPECT_EQ(queries.data().flights.at(2)->weekly_distance(), 501);
}

TEST_F(AirlineTest, InvalidDepartures) {
    EXPECT_THROW(RegularFlight(route, 0), std::invalid_argument);
}

TEST_F(AirlineTest, InvalidRoute) {
    route.distance = 0;
    EXPECT_THROW(CharterFlight{route}, std::invalid_argument);
    route.distance = 1;
    route.destination = " ";
    EXPECT_THROW(CharterFlight{route}, std::invalid_argument);
}

TEST_F(AirlineTest, UpdateAircraft) {
    commands.update_aircraft(1, "B737");
    EXPECT_EQ(queries.data().aircraft.at(1), "B737");
}

TEST_F(AirlineTest, UpdatePilot) {
    commands.update_pilot(2, "Ivanov");
    EXPECT_EQ(queries.data().pilots.at(2), "Ivanov");
}

TEST_F(AirlineTest, InvalidRecord) {
    EXPECT_THROW(commands.add_pilot(0, "Ivanov"), std::invalid_argument);
    EXPECT_THROW(commands.add_aircraft(2, ""), std::invalid_argument);
    EXPECT_THROW(commands.update_pilot(2, " "), std::invalid_argument);
}

TEST_F(AirlineTest, DuplicateId) {
    add_flights();
    EXPECT_THROW(commands.add_aircraft(1, "A321"), std::invalid_argument);
    EXPECT_THROW(commands.add_pilot(2, "Ivanov"), std::invalid_argument);
    EXPECT_THROW(commands.add_flight(1, std::make_shared<CharterFlight>(route)),
                 std::invalid_argument);
    EXPECT_EQ(queries.data().flights.at(1)->type(), "Regular");
}

TEST_F(AirlineTest, UnknownId) {
    EXPECT_THROW(commands.remove_pilot(5), std::out_of_range);
    EXPECT_THROW(commands.update_aircraft(5, "A321"), std::out_of_range);
    EXPECT_THROW(commands.remove_flight(1), std::out_of_range);
}

TEST_F(AirlineTest, MissingAircraft) {
    route.aircraft_id = 4;
    EXPECT_THROW(commands.add_flight(1, std::make_shared<CharterFlight>(route)),
                 std::invalid_argument);
}

TEST_F(AirlineTest, MissingPilotOnUpdate) {
    add_flights();
    route.pilot_id = 4;
    EXPECT_THROW(commands.update_flight(1, std::make_shared<CharterFlight>(route)),
                 std::invalid_argument);
    EXPECT_EQ(queries.data().flights.at(1)->route().pilot_id, 2);
}

TEST_F(AirlineTest, NullFlight) {
    EXPECT_THROW(commands.add_flight(1, nullptr), std::invalid_argument);
}

TEST_F(AirlineTest, UpdateFlight) {
    add_flights();
    commands.update_flight(1, std::make_shared<CharterFlight>(route));
    EXPECT_EQ(queries.data().flights.at(1)->weekly_distance(), 2500);
}

TEST_F(AirlineTest, RecordsInUse) {
    add_flights();
    EXPECT_THROW(commands.remove_aircraft(1), std::logic_error);
    EXPECT_THROW(commands.remove_pilot(2), std::logic_error);
}

TEST_F(AirlineTest, RemoveRecords) {
    commands.add_flight(1, std::make_shared<CharterFlight>(route));
    commands.remove_flight(1);
    commands.remove_aircraft(1);
    commands.remove_pilot(2);
    EXPECT_TRUE(queries.data().flights.empty());
    EXPECT_TRUE(queries.data().pilots.empty());
    EXPECT_TRUE(queries.data().aircraft.empty());
}

TEST_F(AirlineTest, DistanceBoundary) {
    add_flights();
    EXPECT_EQ(queries.count(DistanceCriterion(2500)), 1u);
    EXPECT_EQ(queries.count(DistanceCriterion(2501)), 0u);
    EXPECT_EQ(queries.count(DistanceCriterion(501)), 2u);
}

TEST_F(AirlineTest, Destination) {
    add_flights();
    auto result = queries.select(DestinationCriterion("New York"));
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result.front().first, 1);
    EXPECT_EQ(queries.count(DestinationCriterion("York")), 0u);
}

TEST_F(AirlineTest, RemoveByCriterion) {
    add_flights();
    commands.remove_if(DestinationCriterion("Omsk"));
    EXPECT_EQ(queries.data().flights.size(), 1u);
    EXPECT_TRUE(queries.data().flights.contains(1));
}

TEST_F(AirlineTest, AverageDistance) {
    add_flights();
    EXPECT_DOUBLE_EQ(queries.average_distance(), 1500.5);
}

TEST_F(AirlineTest, EmptyTable) {
    EXPECT_DOUBLE_EQ(queries.average_distance(), 0.0);
    EXPECT_TRUE(queries.top(5).empty());
    EXPECT_TRUE(queries.select(DistanceCriterion(0)).empty());
}

TEST_F(AirlineTest, TopLimits) {
    add_flights();
    EXPECT_TRUE(queries.top(0).empty());
    EXPECT_EQ(queries.top(10).size(), 2u);
    auto result = queries.top(1);
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result.front().first, 1);
}

TEST_F(AirlineTest, TopTie) {
    add_flights();
    commands.add_flight(3, std::make_shared<CharterFlight>(route));
    auto result = queries.top(2);
    ASSERT_EQ(result.size(), 2u);
    EXPECT_EQ(result[0].first, 1);
    EXPECT_EQ(result[1].first, 3);
}

TEST_F(AirlineTest, CustomFlightAndCriterion) {
    class Shuttle : public Flight {
    public:
        using Flight::Flight;
        std::string type() const override { return "Shuttle"; }
        int departures() const override { return 7; }
    };

    class DailyCriterion : public Criterion {
    public:
        bool matches(const Flight& flight) const override {
            return flight.departures() == 7;
        }
    };

    add_flights();
    commands.add_flight(3, std::make_shared<Shuttle>(route));
    EXPECT_EQ(queries.count(DailyCriterion()), 1u);
    auto result = queries.select(DailyCriterion());
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result.front().second->weekly_distance(), 17500);
    commands.remove_if(DailyCriterion());
    EXPECT_EQ(queries.count(DailyCriterion()), 0u);
}
