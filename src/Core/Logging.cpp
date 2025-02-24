#include "Vortex/Core/Logging.h"
#include "Vortex/Vulkan/VulkanUtils.h"

namespace Vortex {
    static MessageCallback s_MessageCallback;

    void SetMessageCallback(const MessageCallback& callback)
    {
        s_MessageCallback = callback;
        VulkanUtils::SetMessageCallback(callback);
    }

    void SendMessageToCallback(const Message& message)
    {
        s_MessageCallback(message);
    }

} // namespace Vortex
