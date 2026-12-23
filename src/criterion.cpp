#include "criterion.hpp"

#include <stdexcept>
#include <utility>

DistanceCriterion::DistanceCriterion(int min_distance)
    : min_distance_(min_distance) {
    if (min_distance < 0) {
        throw std::invalid_argument("Negative distance");
    }
}

bool DistanceCriterion::matches(const Flight& flight) const {
    return flight.route().distance >= min_distance_;
}

DestinationCriterion::DestinationCriterion(std::string destination)
    : destination_(std::move(destination)) {}

bool DestinationCriterion::matches(const Flight& flight) const {
    return flight.route().destination == destination_;
}
