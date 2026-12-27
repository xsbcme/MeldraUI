#include "recipes/Menu.h"
#include <iostream>
#ifdef IMGUI_VERSION
#error Usage recipes must depend only on public product APIs.
#endif

int main()
{
    meldra::Runtime runtime;
    violet_ui::Context ui(runtime);
    violet_ui_examples::MenuState state;
    violet_ui_examples::ConfigureAppearance(ui);
    // Synthetic headless test metrics only. A real host reports the current system window metrics.
    meldra::FrameInfo info{{96, {1400, 1000}, {1920, 1080}}};
    std::size_t vertices = 0;
    for (int page = 0; page < 6; ++page)
    {
        state.menu.selectedPage = page;
        state.overlays.confirmation.open = page == 1;
        for (int frameIndex = 0; frameIndex < 3; ++frameIndex)
        {
            auto frame = runtime.BeginFrame(info);
            if (page == 5)
            {
                state.cards.masonry = frameIndex == 1;
                state.cards.showMiddle = frameIndex != 2;
            }
            violet_ui_examples::DrawMenu(ui, state, info.display);
            auto output = frame.End();
            if (output.VertexCount() == 0)
                return 1;
            vertices += output.VertexCount();
        }
    }
    std::cout << vertices << " recipe vertices\n";
}
