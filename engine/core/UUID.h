#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace LAEEB {

    class UUID {
    public:
        UUID();
        UUID(uint64_t uuid);
        UUID(const UUID&) = default;

        operator uint64_t() const { return m_UUID; }
        std::string ToString() const;

    private:
        uint64_t m_UUID;
    };

} // namespace LAEEB

namespace std {
    template <typename T> struct hash;

    template<>
    struct hash<LAEEB::UUID> {
        size_t operator()(const LAEEB::UUID& uuid) const {
            return (uint64_t)uuid;
        }
    };
}
