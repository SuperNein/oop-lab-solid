#pragma once

#include "flight.hpp"

class Criterion {
public:
    virtual ~Criterion() = default;

    virtual bool matches(const Flight& flight) const = 0;
};

class DistanceCriterion : public Criterion {
public:
    explicit DistanceCriterion(int min_distance);
    bool matches(const Flight& flight) const override;

private:
    int min_distance_{};
};

class DestinationCriterion : public Criterion {
public:
    explicit DestinationCriterion(std::string destination);
    bool matches(const Flight& flight) const override;

private:
    std::string destination_;
};
