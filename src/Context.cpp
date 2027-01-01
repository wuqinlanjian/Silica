#include "silica/Context.h"

#include "ContextState.h"

#include <utility>

namespace silica {
namespace {
thread_local detail::ContextState* active = nullptr;
}

detail::ContextState& detail::current() {
    if (active) return *active;
    // Existing unscoped callers share one default context.
    static ContextState fallback;
    return fallback;
}

Context::Context(std::string rootPath) : m_state(new detail::ContextState) {
    ContextScope scope(*this);
    runtime::SetRootPath(std::move(rootPath));
}

Context::~Context() {
    ContextScope scope(*this);
    delete m_state;
}

ContextScope::ContextScope(Context& context) noexcept : m_previous(std::exchange(active, context.m_state)) {}
ContextScope::~ContextScope() { active = m_previous; }

} // namespace silica
