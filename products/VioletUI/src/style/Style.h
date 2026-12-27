#include <meldra/detail/Ui.h>
#pragma once
#include "state/ContextState.h"
#include <meldra/containers/Container.h>
#include <violet_ui/Context.h>
namespace violet_ui::style
{
struct StatusTone
{
    meldra::Color surface, border, messageSurface;
};
struct Colors
{
    StatusTone neutralTone, primaryTone, successTone, warningTone, errorTone;
    meldra::Color onPrimary, selected, selectedHovered, selectedPressed, selectedBorder;
    meldra::Color textSelection, avatarSurface, avatarBorder;
    meldra::Color accent;
    meldra::Color shell;
    meldra::Color body;
    meldra::Color card;
    meldra::Color element;
    meldra::Color border;
    meldra::Color text;
    meldra::Color muted;
    meldra::Color hovered;
    meldra::Color pressed;
    meldra::Color primary;
    meldra::Color primaryHovered;
    meldra::Color primaryPressed;
    meldra::Color toggleHovered;
    meldra::Color togglePressed;
    meldra::Color knob;
    meldra::Color success;
    meldra::Color warning;
    meldra::Color error;
    meldra::Color tooltipSurface;
    meldra::Color popoverSurface;
    meldra::Color colorCheckerDark;
    meldra::Color colorCheckerLight;
    meldra::Color scrollbarTrack;
    meldra::Color scrollbarThumb;
    meldra::Color scrollbarHovered;
    meldra::Color scrollbarActive;
    meldra::Color navigationSelected;
    meldra::Color navigationHovered;
    meldra::Color navigationPressed;
    meldra::Color frameHovered;
    meldra::Color frameActive;
    meldra::Color focus;
    meldra::Color messageSurface, dialogSurface, dialogBackdrop;
    meldra::Color loadingBackdrop;
};
struct Metrics
{
    float iconSize, iconButtonSize, spinnerSize, spinnerStroke, feedbackPadding, feedbackGap, feedbackRadius;
    float paginationItem, paginationGap, paginationRadius, paginationPaddingX, paginationJumperWidth;
    float messageWidth, messagePadding, messageGap, messageInset, messageRadius;
    float messageIconSize, messageIconGap;
    float dialogPadding, dialogHeader, dialogFooter, dialogRadius, dialogGap;
    float closeButtonSize, closeButtonGlyph, closeButtonRadius;
    float control;
    float horizontalPadding;
    float verticalPadding;
    float elementRadius;
    float itemGap;
    float width;
    float height;
    float rail;
    float title;
    float shellRadius;
    float brandTop;
    float brandSize;
    float navigationTop;
    float navigationBottom;
    float headingX;
    float headingY;
    float descriptionY;
    float contentInset;
    float contentPadding;
    float contentBottom;
    float navigationItem;
    float navigationGap;
    float navigationRadius;
    float navigationMarkerInset;
    float navigationMarkerWidth;
    float navigationMarkerHeight;
    float cardPadding;
    float cardRadius;
    float buttonHeight;
    float buttonMinimumWidth;
    float buttonPreferredWidth;
    float buttonRadius;
    float buttonPaddingX;
    float buttonPaddingY;
    float toggleWidth;
    float toggleTrackHeight;
    float toggleKnobRadius;
    float formBreakpoint;
    float fieldWidth;
    float labelGap;
    float stackedLabelGap;
    float formItemGap;
    float choiceBox;
    float choiceGap;
    float choiceRadius;
    float choicePaddingY;
    float sliderTrack;
    float sliderThumb;
    float sliderGrab;
    float sliderValueGap;
    float sliderValuePadding;
    float sliderValueBreakpoint;
    float sliderMinimumWidth;
    float sliderPreferredWidth;
    float sliderRadius;
    float selectionPadding;
    float selectionGap;
    float selectionRadius;
    float selectionItemRadius;
    float selectionItemPadding;
    float selectionMinimumWidth;
    float tabGap;
    float tabRadius;
    float tabPadding;
    float tabContentGap;
    float tabIndicatorWidth;
    float tableRowHeight, tableHeaderHeight, tablePaddingX, tablePaddingY, tableSectionGap;
    float collapseIndent;
    float collapseGap;
    float collapseRadius;
    float collapseLabelInset;
    float collapseEndPadding;
    float collapseIconInset;
    float progressTrack;
    float progressValueGap;
    float progressValuePadding;
    float progressValueBreakpoint;
    float colorMinimumWidth;
    float colorPreferredWidth;
    float colorChannelMinimum;
    float colorBar;
    float colorGap;
    float colorLabelGap;
    float colorPreviewHeight;
    float colorChecker;
    float popoverRadius;
    float popoverBoundary;
    float popoverPadding;
    float tooltipPaddingX;
    float tooltipPaddingY;
    float tooltipRadius;
    float tooltipBoundary;
    float avatarBorder;
    float avatarTextInset;
    float tagMinimumWidth;
    float tagHeight;
    float tagPaddingX;
    float tagPaddingY;
    float tagRadius;
    float badgeDot;
    float badgeHeight;
    float badgePaddingX;
    float badgePaddingY;
    float dividerGap;
    float choiceGroupGap;
    float font, smallFont, titleFont, brandFont;
    float borderWidth, focusWidth, iconWidth, disabledAlpha, animationRate;
};
struct ResolvedTheme
{
    Colors colors;
    Metrics metrics;
};
struct ThemeAccess
{
    static const ResolvedTheme &Get(const Context &ui)
    {
        return *ui.impl_->style_;
    }
};
inline const ResolvedTheme &Get(const Context &ui)
{
    return ThemeAccess::Get(ui);
}
ResolvedTheme Resolve(const Theme &theme);
meldra::ui::Style EngineStyle(const ResolvedTheme &theme, const meldra::display::ScaleContext &scale);
// Alpha is applied only at drawing time, never cached in resolved colors.
meldra::Color Mix(meldra::Color from, meldra::Color to, float amount);
inline meldra::Color Color(meldra::Color color)
{
    meldra::ui::Vec4 value = meldra::ui::Unpack(color);
    value.w *= meldra::ui::appearance::Current().Alpha;
    return meldra::ui::Pack(value);
}
void DrawSurface(Context &ui, const meldra::containers::ContainerSnapshot &container, meldra::Color color,
                 float radiusPx);
} // namespace violet_ui::style
