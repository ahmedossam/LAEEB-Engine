#pragma once

#include <cstdint>

namespace engine::simulation {

class ISolver {
public:
    virtual ~ISolver() = default;
    virtual void reset() = 0;
    virtual void step(float dt) = 0;
    virtual void upload() = 0;
};

class SimulationClock {
public:
    explicit SimulationClock(float fixedStep = 1.0f / 60.0f)
        : fixedStep_(fixedStep) {}

    template <typename StepFn>
    void advance(float frameDt, StepFn&& stepFn) {
        accumulator_ += frameDt;
        constexpr std::uint32_t maxSubsteps = 8;
        std::uint32_t steps = 0;
        while (accumulator_ >= fixedStep_ && steps++ < maxSubsteps) {
            stepFn(fixedStep_);
            accumulator_ -= fixedStep_;
        }
    }

    [[nodiscard]] float interpolationAlpha() const {
        return accumulator_ / fixedStep_;
    }

private:
    float fixedStep_;
    float accumulator_ = 0.0f;
};

} // namespace engine::simulation
