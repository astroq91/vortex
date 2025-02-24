#pragma once

#include <functional>
#include <queue>
#include <stdint.h>

namespace Vortex {
    class DeferredResourceManager {
    public:
        void Init(uint32_t maxFramesInFlight);

        void Update(uint32_t currentFrame);

        DeferredResourceManager() = default;
        ~DeferredResourceManager();

        void EnqueueDeferredAction(uint32_t index,
                                   const std::function<void()>& action);

        void EnqueueDeferredDestruction(const std::function<void()>& action);

    private:
        std::vector<std::queue<std::function<void()>>> m_ActionQueues;
        std::vector<std::queue<std::function<void()>>> m_DestructionQueues;

        uint32_t m_CurrentFrame = 0;
    };
} // namespace Vortex
