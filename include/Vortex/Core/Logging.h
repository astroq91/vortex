#include <Vortex/Core/Message.h>

// Kept for legacy reasons
namespace Vortex {
    void SetMessageCallback(const MessageCallback& callback);
    void SendMessageToCallback(const Message& message);
} // namespace Vortex
