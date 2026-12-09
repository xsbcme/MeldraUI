#include "DemoMenu.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <meldra/demo/Host.h>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>
#define VIOLET_WIDEN_IMPL(s) L##s
#define VIOLET_WIDEN(s) VIOLET_WIDEN_IMPL(s)
int main(int argc, char **argv)
{
    using namespace violet_ui;
    example::DemoState state;
    int initialPage = static_cast<int>(example::DemoPage::Style);
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]).starts_with("--page="))
            initialPage = std::atoi(argv[i] + 7);
    state.menu.selectedPage = initialPage;
    std::vector<char *> arguments(argv, argv + argc);
    bool smoke = false, explicitFrames = false;
    for (int i = 1; i < argc; ++i)
    {
        smoke |= std::string_view(argv[i]) == "--smoke-test";
        explicitFrames |= std::string_view(argv[i]).starts_with("--frames=");
    }
    std::string smokeFrames =
        "--frames=" + std::to_string(example::DemoPageCount * example::DemoFramesPerPage);
    if (smoke && !explicitFrames)
        arguments.push_back(smokeFrames.data());
    std::unique_ptr<Context> ui;
    std::filesystem::path executable = std::filesystem::absolute(argv[0]);
    return meldra::demo::Run(
        static_cast<int>(arguments.size()), arguments.data(),
        L"VioletUI / " VIOLET_WIDEN(VIOLET_DEMO_BACKEND),
        {[&](meldra::Runtime &runtime) {
             std::ifstream file(executable.parent_path() / "assets/NotoSansSC-Regular.otf",
                                std::ios::binary | std::ios::ate);
             if (!file)
                 throw std::runtime_error("Bundled font not found next to demo executable");
             size_t count = static_cast<size_t>(file.tellg());
             std::vector<std::byte> bytes(count);
             file.seekg(0);
             file.read(reinterpret_cast<char *>(bytes.data()), static_cast<std::streamsize>(count));
             if (!file)
                 throw std::runtime_error("Cannot read bundled font");
             ui = std::make_unique<Context>(runtime, runtime.AddFont(bytes));
         },
         [&](const meldra::demo::Frame &frame) {
             std::optional<float> scrollTo;
             if (frame.smokeTest)
             {
                 const auto pageFrame = frame.index % example::DemoFramesPerPage;
                 // Exercise offscreen card slots too, at both normal and narrow viewport sizes.
                 if (pageFrame >= 2 && pageFrame <= 6 && pageFrame % 2 == 0)
                     scrollTo = static_cast<float>(pageFrame / 2) * 550;
                 if (pageFrame >= 9 && pageFrame <= 19 && pageFrame % 2 == 1)
                     scrollTo = static_cast<float>((pageFrame - 9) / 2) * 600;
                 if (pageFrame == 19)
                     scrollTo = 100000.f;
                 if (pageFrame == 22)
                     scrollTo = 0.f;
                 state.menu.selectedPage =
                     static_cast<int>((frame.index / example::DemoFramesPerPage) % example::DemoPageCount);
                 if (frame.index % example::DemoFramesPerPage == 0 ||
                     frame.index % example::DemoFramesPerPage == 21)
                     state.menu.placement.Reset();
                 if (state.menu.selectedPage == static_cast<int>(example::DemoPage::Overlays))
                 {
                     const auto step = frame.index % example::DemoFramesPerPage;
                     if (step == 1)
                     {
                         ui->Messages().Info("普通消息", {.duration = 0.25f});
                         ui->Messages().Success("成功消息", {.duration = 0.25f});
                         ui->Messages().Warning("警告消息", {.duration = 0.25f, .showClose = true});
                         ui->Messages().Error("错误消息", {.duration = 0.25f, .showClose = true});
                         state.overlays.dialog.open = true;
                     }
                     if (step == 8)
                         state.overlays.nested.open = true;
                     if (step == 16)
                         state.overlays.nested.open = false;
                     if (step == 20)
                         state.overlays.dialog.open = false;
                     if (step == 21)
                         state.overlays.confirmation.open = true;
                     if (step == 23)
                         state.overlays.confirmation.open = false;
                 }
             }
             example::DrawDemo(*ui, state, frame.display, scrollTo);
         },
         [&] { ui.reset(); }});
}
