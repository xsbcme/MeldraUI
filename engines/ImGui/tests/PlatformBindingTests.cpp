#include <atomic>
#include <future>
#include <imgui.h>
#include <iostream>
#include <meldra/detail/Engine.h>
#include <meldra/runtime/Runtime.h>
#include <memory>
#include <stdexcept>
#include <thread>

namespace
{
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
void CheckClipboard(meldra::Runtime &runtime, const char *expected)
{
    meldra::detail::RuntimeAccess::Activate(runtime);
    Require(std::string(ImGui::GetClipboardText()) == expected, "Unexpected clipboard callback");
    ImGui::SetClipboardText("written");
}
void Tests()
{
    meldra::Runtime runtime;
    int reads = 0, writes = 0;
    std::weak_ptr<int> captured;
    auto bind = [&] {
        auto resource = std::make_shared<int>(1);
        captured = resource;
        return runtime.BindPlatformServices({[&, resource] {
                                                 ++reads;
                                                 return std::string("bound");
                                             },
                                             [&, resource](auto) { ++writes; }});
    };
    auto binding = bind();
    CheckClipboard(runtime, "bound");
    Require(reads == 1 && writes == 1, "Binding did not dispatch callbacks");
    std::thread([binding = std::move(binding)]() mutable { binding.Reset(); }).join();
    Require(captured.expired(), "Off-thread revocation retained host resources");
    CheckClipboard(runtime, "");
    Require(reads == 1 && writes == 1, "Revoked callbacks remained installed");

    binding = bind();
    auto frame = runtime.BeginFrame({{96, {640, 480}, {640, 480}}});
    binding = {};
    Require(captured.expired(), "In-frame move assignment retained callbacks");
    CheckClipboard(runtime, "");
    frame.End();
    {
        auto temporary = bind();
        auto canceled = runtime.BeginFrame({{96, {640, 480}, {640, 480}}});
        // Destroy the binding while the frame is still active.
        {
            auto inFrame = std::move(temporary);
        }
        CheckClipboard(runtime, "");
    }
    Require(captured.expired(), "In-frame destruction retained callbacks");

    auto old = bind();
    auto replacement = runtime.BindPlatformServices({[] { return std::string("replacement"); }, {}});
    old.Reset();
    CheckClipboard(runtime, "replacement");
    runtime.SetPlatformServices({[] { return std::string("unscoped"); }, {}});
    replacement.Reset();
    CheckClipboard(runtime, "unscoped");

    meldra::PlatformBinding selfRevoking;
    selfRevoking = runtime.BindPlatformServices({[&] {
                                                     selfRevoking.Reset();
                                                     return std::string("last");
                                                 },
                                                 {}});
    CheckClipboard(runtime, "last");
    CheckClipboard(runtime, "");

    std::promise<void> entered, revokeStarted;
    auto callbackEntered = entered.get_future();
    auto started = revokeStarted.get_future();
    std::atomic<bool> callbackActive = false, overlapped = false;
    auto concurrent = runtime.BindPlatformServices({[&] {
                                                        callbackActive = true;
                                                        entered.set_value();
                                                        started.get();
                                                        callbackActive = false;
                                                        return std::string("active");
                                                    },
                                                    {}});
    std::thread revoker([binding = std::move(concurrent), &callbackEntered, &revokeStarted, &callbackActive,
                         &overlapped]() mutable {
        callbackEntered.get();
        revokeStarted.set_value();
        binding.Reset();
        overlapped = callbackActive.load();
    });
    CheckClipboard(runtime, "active");
    revoker.join();
    Require(!overlapped, "Reset returned while a callback was active");
    CheckClipboard(runtime, "");

    meldra::PlatformBinding survivor;
    {
        meldra::Runtime temporary;
        survivor = temporary.BindPlatformServices({[] { return std::string("gone"); }, {}});
    }
    std::thread([binding = std::move(survivor)] {}).join();
}
} // namespace
int main()
{
    try
    {
        Tests();
        std::cout << "Platform binding lifecycle passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
