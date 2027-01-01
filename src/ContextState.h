#pragma once

#include "silica/Handlers.h"
#include "silica/Input.h"
#include "silica/Runtime.h"
#include "silica/WidgetFactory.h"

#include <map>
#include <mutex>
#include <unordered_map>

namespace silica::detail {

struct ContextState {
    std::mutex       runtimeMutex;
    std::string      root;
    runtime::LogSink sink;

    std::mutex dataMutex;
    std::unordered_map<std::string, Variant> values;
    std::unordered_map<std::string, std::vector<std::weak_ptr<DataObserver>>> observers;

    struct {
        std::mutex mutex;
        std::unordered_map<std::string, SilicaHandlers::ActionHandler> actions;
        std::unordered_map<std::string, SilicaHandlers::ValueHandler>  values;
    } handlers;

    struct {
        std::mutex mutex;
        std::once_flag builtins;
        std::unordered_map<std::string, WidgetFactory::Creator> creators;
    } factory;

    std::mutex keyframeMutex;
    std::map<std::string, KeyframeSet> keyframes;
    FocusManager focus;

    // Destroy mounted trees before the services used by their widgets.
    std::mutex documentMutex;
    std::map<std::string, WidgetPtr> documents;
};

ContextState& current();

} // namespace silica::detail
