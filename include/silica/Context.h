#pragma once

#include "Api.h"

#include <string>

namespace silica {
namespace detail {
struct ContextState;
}

// Own one per mod. Release event listeners and external widget references
// before destroying the context, while the mod's callback code is still loaded.
class SILICA_API Context final {
public:
    explicit Context(std::string rootPath = {});
    ~Context();
    Context(Context const&)            = delete;
    Context& operator=(Context const&) = delete;

private:
    friend class ContextScope;
    detail::ContextState* m_state;
};

// Selects this context on the calling thread. Enter at each mod callback
// boundary, including render/input. Nested scopes restore the previous mod.
class SILICA_API ContextScope final {
public:
    explicit ContextScope(Context& context) noexcept;
    ~ContextScope();
    ContextScope(ContextScope const&)            = delete;
    ContextScope& operator=(ContextScope const&) = delete;

private:
    detail::ContextState* m_previous;
};

} // namespace silica
