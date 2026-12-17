#pragma once
#include <array>
#include <meldra/containers/Container.h>
#include <meldra/detail/Engine.h>
#include <meldra/detail/Ui.h>
#include <meldra/overlays/DialogContainer.h>
#include <meldra/overlays/FloatingContainer.h>
#include <string>
#include <unordered_map>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct Context::Impl
{
    explicit Impl(meldra::Runtime &runtime);
    ~Impl();
    struct Animation
    {
        float value;
        int lastFrame;
    };
    struct CardFooterHeight
    {
        float height;
        float scale;
        int lastFrame;
    };
    meldra::FontHandle font_;
    meldra::Runtime *runtime_;
    const void *captureOwner_ = nullptr;
    meldra::display::ScaleContext scale_;
    meldra::containers::ContainerRuntime containers_;
    meldra::overlays::FloatingRuntime floating_;
    meldra::overlays::DialogRuntime dialogs_;
    MessageService messages_;
    meldra::geometry::Rect menuBounds_;
    bool menuSurfaceActive_ = false;

    struct ColorEditor
    {
        float hue = 0, saturation = 0;
        int lastFrame = 0;
    };
    std::unordered_map<meldra::ControlId, ColorEditor> colorEditors_;
    struct ColorDraft
    {
        std::array<char, 32> text{};
        std::string observed;
        bool active = false, error = false, dirty = false;
        int lastFrame = -1;
    };
    std::unordered_map<meldra::ControlId, ColorDraft> colorDrafts_;
    struct TabStrip
    {
        float offset = 0, viewport = 0, content = 0, activeStart = 0, activeEnd = 0;
        std::string activeId;
        int lastFrame = -1;
    };
    std::unordered_map<meldra::ControlId, TabStrip> tabStrips_;
    struct TableRegions
    {
        std::array<float, 5> heights{};
        float scale = 0;
        int lastFrame = -1;
    };
    std::unordered_map<meldra::ControlId, TableRegions> tableRegions_;
    struct TableCellHeight
    {
        float height, width, scale;
        int lastFrame;
    };
    std::unordered_map<meldra::ControlId, TableCellHeight> tableCellHeights_;
    std::unordered_map<meldra::ControlId, Animation> animations_;
    std::unordered_map<meldra::ControlId, CardFooterHeight> cardFooterHeights_;
    int lastPrune_ = 0;
    Theme theme_;
    std::unique_ptr<const style::ResolvedTheme> style_;
    unsigned styleDepth_ = 0;
};
namespace detail
{
struct UiAccess
{
    static void RememberTableCellHeight(Context &ui, meldra::ControlId id, float height, float width,
                                        float scale, int frame)
    {
        Get(ui).tableCellHeights_.insert_or_assign(
            id, Context::Impl::TableCellHeight{height, width, scale, frame});
    }
    static Context::Impl &Get(Context &ui)
    {
        return *ui.impl_;
    }
    static const Context::Impl &Get(const Context &ui)
    {
        return *ui.impl_;
    }
    static meldra::Runtime &Runtime(Context &ui)
    {
        return *ui.impl_->runtime_;
    }
    static meldra::FontHandle Font(Context &ui)
    {
        return ui.impl_->font_;
    }
    static meldra::containers::ContainerRuntime &Containers(Context &ui)
    {
        return ui.impl_->containers_;
    }
    static meldra::overlays::FloatingRuntime &Floating(Context &ui)
    {
        return ui.impl_->floating_;
    }
    static meldra::overlays::DialogRuntime &Dialogs(Context &ui)
    {
        return ui.impl_->dialogs_;
    }
    static void BeginFrame(Context &ui, const meldra::display::DisplayMetrics &metrics);
    static float Animate(Context &ui, meldra::ControlId id, float target);
};
} // namespace detail
} // namespace violet_ui
