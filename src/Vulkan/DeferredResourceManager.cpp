#include <Vortex/Vulkan/DeferredResourceManager.h>

namespace Vortex {
    void DeferredResourceManager::Init(uint32_t maxFramesInFlight)
    {
        m_ActionQueues.resize(maxFramesInFlight);
        m_DestructionQueues.resize(maxFramesInFlight);
    }

    void DeferredResourceManager::Update(uint32_t currentFrame)
    {
        m_CurrentFrame = currentFrame;

        for (size_t i = 0; i < m_ActionQueues[currentFrame].size(); i++) {
            auto& func = m_ActionQueues[currentFrame].front();
            func();
            m_ActionQueues[currentFrame].pop();
        }

        for (size_t i = 0; i < m_DestructionQueues[currentFrame].size(); i++) {
            auto& func = m_DestructionQueues[currentFrame].front();
            func();
            m_DestructionQueues[currentFrame].pop();
        }
    }

    DeferredResourceManager::~DeferredResourceManager()
    {
        for (auto& queue : m_DestructionQueues) {
            size_t queueSize = queue.size();
            for (size_t i = 0; i < queueSize; i++) {
                auto& func = queue.front();
                func();
                queue.pop();
            }
        }
    }

    void DeferredResourceManager::EnqueueDeferredAction(
        uint32_t index, const std::function<void()>& action)
    {
        m_ActionQueues[index].push(action);
    }

    void DeferredResourceManager::EnqueueDeferredDestruction(
        const std::function<void()>& action)
    {
        m_DestructionQueues[m_CurrentFrame].push(action);
    }
} // namespace Vortex
