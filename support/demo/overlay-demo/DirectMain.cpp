#include "OverlayScene.h"
#include <cwchar>
#include <cstdio>
#include <cstdlib>
#include <string_view>
int wmain(int argc, wchar_t **argv)
{
    meldra::demo::overlay::SceneOptions options;
    options.title = L"MeldraUI Overlay - direct EXE";
    for (int i = 1; i < argc; ++i)
    {
        const std::wstring_view arg = argv[i];
        if (arg == L"--show-in-capture")
            options.excludeFromCapture = false;
        else if (arg == L"--click-through")
            options.clickThrough = true;
        else if (arg.starts_with(L"--seconds="))
            options.holdSeconds = std::wcstod(arg.substr(10).data(), nullptr);
        else if (arg.starts_with(L"--toggle-key="))
            options.toggleVirtualKey = static_cast<unsigned>(std::wcstoul(arg.substr(13).data(), nullptr, 0));
    }
    std::printf("Direct overlay: %s, clickThrough=%s. Close overlay or Alt+F4 to exit.\n",
                options.excludeFromCapture ? "capture-excluded" : "capture-visible",
                options.clickThrough ? "true" : "false");
    return meldra::demo::overlay::RunOverlayScene(options);
}
