#include "silica/Silica.h"

#include "ContextState.h"

#include <mutex>
#include <utility>

namespace silica {

void Silica::SetRootPath(std::string path) { runtime::SetRootPath(std::move(path)); }

std::string Silica::RootPath() { return runtime::RootPath(); }

std::string Silica::ResolvePath(std::string_view path) { return runtime::ResolvePath(path); }

void Silica::SetLogSink(runtime::LogSink sink) { runtime::SetLogSink(std::move(sink)); }

UIWidgetPtr Silica::CompileFile(std::string const& filepath, std::string const& fallbackSource) {
    UIWidgetPtr root = UICompiler::CompileFile(filepath, fallbackSource);

    auto& state = detail::current();
    auto const key = runtime::ResolvePath(filepath);
    UIWidgetPtr previous;
    {
        std::lock_guard lock(state.documentMutex);
        previous = std::exchange(state.documents[key], root);
    }
    return root;
}

UIWidgetPtr Silica::ReloadUI(std::string const& filepath) {
    std::string const key = runtime::ResolvePath(filepath);

    auto& state = detail::current();
    bool mounted;
    {
        std::lock_guard lock(state.documentMutex);
        mounted = state.documents.contains(key);
    }
    if (!mounted) {
        runtime::Log("silica: ReloadUI('" + filepath + "') before CompileFile; nothing to replace");
        return nullptr;
    }

    SilCompileResult fresh = UICompiler::CompileFile(filepath);
    UIWidgetPtr      replacement;
    if (fresh.ok()) {
        replacement = std::move(fresh.root);
        runtime::Log("silica: reloaded '" + key + "'");
    } else {
        for (auto const& diagnostic : fresh.diagnostics) {
            runtime::Log(FormatDiagnostic(diagnostic, fresh.origin));
        }
        runtime::Log("silica: reload of '" + key + "' failed; keeping the previous tree");
    }

    std::lock_guard lock(state.documentMutex);
    auto& root = state.documents.at(key);
    if (replacement) root.swap(replacement);
    return root;
}

UIWidgetPtr Silica::CurrentUI(std::string const& filepath) {
    std::string const key = runtime::ResolvePath(filepath);
    auto& state = detail::current();
    std::lock_guard lock(state.documentMutex);
    auto const it = state.documents.find(key);
    return it == state.documents.end() ? nullptr : it->second;
}

} // namespace silica
