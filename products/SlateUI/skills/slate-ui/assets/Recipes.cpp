#include "recipes/Menu.h"
#include <iostream>
#ifdef IMGUI_VERSION
#error Usage recipes must depend only on public product APIs.
#endif

int main()
{
    meldra::Runtime runtime;
    slate_ui::Context ui(runtime);
    slate_ui_examples::MenuState state;
    slate_ui_examples::ConfigureAppearance(ui);
    // Synthetic headless test metrics only. The application supplies real system metrics.
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::size_t vertices = 0;
    for (int frameIndex = 0; frameIndex < 3; ++frameIndex)
    {
        auto frame = runtime.BeginFrame(info);
        slate_ui_examples::DrawMenu(ui, state, info.display);
        auto output = frame.End();
        if (output.VertexCount() == 0)
            return 1;
        vertices += output.VertexCount();
    }
    std::cout << vertices << " recipe vertices\n";
}
