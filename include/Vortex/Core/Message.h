#pragma once
#include <functional>
#include <string>

namespace Vortex {
    enum class MessageType {
        Info,
        Error,
        Warn,
    };

    struct Message {
        MessageType type;
        std::string msg;
    };

    using MessageCallback = std::function<void(const Message&)>;
} // namespace Vortex
