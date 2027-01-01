#include "silica/Silica.h"

#include <cstdio>
#include <memory>
#include <thread>

using namespace silica;

namespace {
int failures = 0;

void check(bool ok, char const* message) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
}
}

int main() {
    int aClicks = 0, bClicks = 0, aLogs = 0, bLogs = 0;
    std::weak_ptr<SilicaWidget> mounted;
    std::weak_ptr<int> callbackOwner;
    {
        Context a("mods\\A"), b("mods/B");
        ContextScope outer(a);
        Silica::SetLogSink([&](std::string_view) { ++aLogs; });
        SilicaHandlers::Register("save", [&, owner = std::make_shared<int>(1)] {
            callbackOwner = owner;
            ++aClicks;
        });
        WidgetFactory::Register("Custom", [] { return std::make_shared<SilicaButton>(); });
        DataStore::Set("title", "first");
        auto button = std::dynamic_pointer_cast<SilicaButton>(Silica::CompileFile(
            "ui/context-test.sil", R"(Custom { text: @title; onClick: "save"; })"
        ));
        check(button && button->text == "first", "consumer-defined factory and binding work across the DLL");
        if (!button) return 1;
        mounted = button;
        FocusManager::Get().Set(button.get());
        RegisterKeyframes({{"pulse", KeyframeSet{"from A"}}});
        int const before = aLogs;
        {
            ContextScope inner(b);
            check(Silica::ResolvePath("file") == "mods/B/file", "B path");
            Silica::SetRootPath("mods/A");
            check(!Silica::CurrentUI("ui/context-test.sil"), "even identical paths have separate trees");
            Silica::SetRootPath("mods/B");
            check(!FocusManager::Get().Current(), "focus is local");
            check(!FindKeyframes("pulse"), "keyframes are local");
            check(!WidgetFactory::Has("Custom"), "custom types are local");
            check(!SilicaHandlers::Has("save") && !DataStore::Has("title"), "B starts clean");
            Silica::SetLogSink([&](std::string_view) { ++bLogs; });
            SilicaHandlers::Register("save", [&] { ++bClicks; });
            DataStore::Set("title", "second");
            auto other = std::dynamic_pointer_cast<SilicaButton>(Silica::CompileFile(
                "ui/context-test.sil", R"(Button { text: @title; onClick: "save"; })"
            ));
            if (other) other->Click();
            check(other && other->text == "second" && bClicks == 1 && aClicks == 0, "B's own button and handler");
            check(bLogs > 0 && aLogs == before, "diagnostics stay in B");
            DataStore::Clear();
            SilicaHandlers::Clear();
        }
        check(Silica::ResolvePath("file") == "mods/A/file", "nested scope restores A");
        check(Silica::CurrentUI("ui/context-test.sil") == button, "A still owns its document");
        check(FocusManager::Get().Current() == button.get() && FindKeyframes("pulse"), "focus and animations restored");
        check(button->text == "first", "B did not notify A's subscribers");
        button->Click();
        check(aClicks == 1 && !callbackOwner.expired(), "A's handler survived B's clear");
        bool workerOk = false;
        std::thread worker([&] {
            if (!Silica::RootPath().empty()) return;
            ContextScope workerScope(b);
            workerOk = Silica::RootPath() == "mods/B" && !DataStore::Has("title");
        });
        worker.join();
        check(workerOk && Silica::RootPath() == "mods/A", "scope selection is thread-local");
        DataStore::Set("title", "updated");
        check(button->text == "updated", "original binding still updates");
        FocusManager::Get().Clear();
        button.reset();
        check(!mounted.expired(), "context owns the mounted document");
    }
    check(mounted.expired() && callbackOwner.expired(), "teardown releases trees and callbacks before mod unload");
    check(Silica::RootPath().empty() && !DataStore::Has("title"), "default context remains untouched");
    return failures ? 1 : 0;
}
