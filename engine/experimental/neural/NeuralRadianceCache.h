#pragma once

#include <glm.hpp>
#include <vector>
#include <cstdint>

namespace LAEEB {

    struct RadianceQuery {
        glm::vec3 Position{ 0.0f };
        glm::vec3 Direction{ 0.0f, 1.0f, 0.0f };
        float Roughness = 0.5f;
    };

    struct RadianceSample {
        RadianceQuery Query;
        glm::vec3 TargetRadiance{ 0.0f };
    };

    class NeuralRadianceCache {
    public:
        NeuralRadianceCache(uint32_t featureDim = 64);
        ~NeuralRadianceCache();

        // Inference: Predict indirect lighting at given surface point
        glm::vec3 QueryRadiance(const RadianceQuery& query);

        // Training: Record path tracing ground truth sample to train the neural cache
        void EnqueueTrainingSample(const RadianceSample& sample);

        // Run training step on collected samples
        void TrainStep(float learningRate = 0.001f);

        size_t GetQueuedSampleCount() const { return m_TrainingQueue.size(); }

    private:
        uint32_t m_FeatureDim;
        std::vector<RadianceSample> m_TrainingQueue;
    };

} // namespace LAEEB
