#include "Style.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
namespace violet_ui::style
{
namespace
{
float Dimension(float value, const char *name)
{
    if (!std::isfinite(value) || value < 0 || value > 100000)
        throw std::invalid_argument(std::string("Invalid theme dimension: ") + name);
    return value;
}
float Positive(float value, const char *name)
{
    Dimension(value, name);
    if (value == 0)
        throw std::invalid_argument(std::string("Theme dimension must be positive: ") + name);
    return value;
}
meldra::Color Opacity(meldra::Color color, int alpha)
{
    return (color & ~0xff000000u) | (((color >> 24) * alpha / 255) << 24);
}
} // namespace
ResolvedTheme Resolve(const Theme &t)
{
    ResolvedTheme result{};
    auto &m = result.metrics;
    auto &c = result.colors;
    const auto &p = t.palette;
    Dimension(t.spacing.xxs, "spacing.xxs");
    Dimension(t.spacing.xs, "spacing.xs");
    Dimension(t.spacing.sm, "spacing.sm");
    Dimension(t.spacing.md, "spacing.md");
    Dimension(t.spacing.lg, "spacing.lg");
    Dimension(t.spacing.xl, "spacing.xl");
    Dimension(t.radii.xs, "radii.xs");
    Dimension(t.radii.sm, "radii.sm");
    Dimension(t.radii.md, "radii.md");
    Dimension(t.radii.lg, "radii.lg");
    Dimension(t.radii.xl, "radii.xl");
    Dimension(t.border.width, "border.width");
    Dimension(t.border.focusWidth, "border.focusWidth");
    Dimension(t.border.iconWidth, "border.iconWidth");
    m.font = Positive(t.typography.body, "typography.body");
    m.smallFont = Positive(t.typography.small, "typography.small");
    m.titleFont = Positive(t.typography.title, "typography.title");
    m.brandFont = Positive(t.typography.brand, "typography.brand");
    m.borderWidth = t.border.width;
    m.focusWidth = t.border.focusWidth;
    m.iconWidth = t.border.iconWidth;
    if (!std::isfinite(t.state.disabledAlpha) || t.state.disabledAlpha < 0 || t.state.disabledAlpha > 1)
        throw std::invalid_argument("Theme disabledAlpha must be in 0..1");
    m.disabledAlpha = t.state.disabledAlpha;
    m.animationRate = Dimension(t.motion.response, "motion.response");
    m.control = Dimension(t.components.control.height.value_or(26), "control.height");
    m.horizontalPadding = Dimension(t.components.control.paddingX.value_or(t.spacing.sm), "control.paddingX");
    m.verticalPadding = Dimension(
        t.components.control.paddingY.value_or(std::max(0.f, (m.control - m.font) / 2)), "control.paddingY");
    m.elementRadius = Dimension(t.components.control.radius.value_or(t.radii.xs), "control.radius");
    m.itemGap = Dimension(t.components.control.itemGap.value_or(t.spacing.xs), "control.itemGap");
    m.width = Dimension(t.components.menu.width.value_or(980), "menu.width");
    m.height = Dimension(t.components.menu.height.value_or(656), "menu.height");
    m.rail = Dimension(t.components.menu.railWidth.value_or(88), "menu.railWidth");
    m.title = Dimension(t.components.menu.headerHeight.value_or(88), "menu.headerHeight");
    m.shellRadius = Dimension(t.components.menu.radius.value_or(t.radii.xl), "menu.radius");
    m.brandTop = Dimension(t.components.menu.brandTop.value_or(30), "menu.brandTop");
    m.brandSize = Dimension(t.components.menu.brandSize.value_or(m.brandFont), "menu.brandSize");
    m.navigationTop = Dimension(t.components.menu.navigationTop.value_or(96), "menu.navigationTop");
    m.navigationBottom =
        Dimension(t.components.menu.navigationBottom.value_or(t.spacing.md), "menu.navigationBottom");
    m.headingX = Dimension(t.components.menu.headingX.value_or(t.spacing.xl), "menu.headingX");
    m.headingY = Dimension(t.components.menu.headingY.value_or(18), "menu.headingY");
    m.descriptionY = Dimension(t.components.menu.descriptionY.value_or(52), "menu.descriptionY");
    m.contentInset = Dimension(t.components.menu.contentInset.value_or(t.spacing.lg), "menu.contentInset");
    m.contentPadding =
        Dimension(t.components.menu.contentPadding.value_or(t.spacing.sm), "menu.contentPadding");
    m.contentBottom = Dimension(t.components.menu.contentBottom.value_or(t.spacing.md), "menu.contentBottom");
    m.navigationItem = Dimension(t.components.navigation.itemSize.value_or(48), "navigation.itemSize");
    m.navigationGap =
        Dimension(t.components.navigation.gap.value_or((t.spacing.sm + t.spacing.md) / 2), "navigation.gap");
    m.navigationRadius = Dimension(t.components.navigation.radius.value_or(t.radii.lg), "navigation.radius");
    m.navigationMarkerInset =
        Dimension(t.components.navigation.markerInset.value_or(t.spacing.sm), "navigation.markerInset");
    m.navigationMarkerWidth =
        Dimension(t.components.navigation.markerWidth.value_or(3), "navigation.markerWidth");
    m.navigationMarkerHeight =
        Dimension(t.components.navigation.markerHeight.value_or(12), "navigation.markerHeight");
    m.cardPadding =
        Dimension(t.components.card.padding.value_or((t.spacing.md + t.spacing.lg) / 2), "card.padding");
    m.cardRadius = Dimension(t.components.card.radius.value_or(t.radii.md), "card.radius");
    m.buttonHeight = Dimension(t.components.button.height.value_or(m.control), "button.height");
    m.buttonMinimumWidth = Dimension(t.components.button.minimumWidth.value_or(32), "button.minimumWidth");
    m.buttonPreferredWidth =
        Dimension(t.components.button.preferredWidth.value_or(100), "button.preferredWidth");
    m.buttonRadius = Dimension(t.components.button.radius.value_or(m.elementRadius), "button.radius");
    m.buttonPaddingX =
        Dimension(t.components.button.paddingX.value_or(m.horizontalPadding), "button.paddingX");
    m.buttonPaddingY = Dimension(t.components.button.paddingY.value_or((t.spacing.xxs + t.spacing.xs) / 2),
                                 "button.paddingY");
    m.closeButtonSize =
        Positive(t.components.closeButton.size.value_or(std::max(m.control, m.font + t.spacing.sm)),
                 "closeButton.size");
    m.closeButtonGlyph =
        Positive(t.components.closeButton.glyphSize.value_or(std::min(m.font * .7f, m.closeButtonSize / 2)),
                 "closeButton.glyphSize");
    m.closeButtonRadius =
        Dimension(t.components.closeButton.radius.value_or(m.elementRadius), "closeButton.radius");
    if (m.closeButtonGlyph > m.closeButtonSize)
        throw std::invalid_argument("CloseButton glyph must fit its hit area");
    m.toggleWidth = Dimension(t.components.toggle.width.value_or(40), "toggle.width");
    m.toggleTrackHeight = Dimension(t.components.toggle.trackHeight.value_or(22), "toggle.trackHeight");
    m.toggleKnobRadius = Dimension(t.components.toggle.knobRadius.value_or(7), "toggle.knobRadius");
    m.formBreakpoint = Dimension(t.components.form.breakpoint.value_or(330), "form.breakpoint");
    m.fieldWidth = Dimension(t.components.form.fieldWidth.value_or(176), "form.fieldWidth");
    m.labelGap = Dimension(t.components.form.labelGap.value_or(t.spacing.md), "form.labelGap");
    m.stackedLabelGap =
        Dimension(t.components.form.stackedLabelGap.value_or(t.spacing.xs), "form.stackedLabelGap");
    m.formItemGap = Dimension(t.components.form.itemGap.value_or(t.spacing.sm), "form.itemGap");
    m.choiceBox = Dimension(t.components.choice.boxSize.value_or(18), "choice.boxSize");
    m.choiceGap = Dimension(t.components.choice.gap.value_or(t.spacing.sm), "choice.gap");
    m.choiceRadius = Dimension(t.components.choice.radius.value_or(t.radii.sm), "choice.radius");
    m.choicePaddingY = Dimension(t.components.choice.paddingY.value_or(t.spacing.xxs), "choice.paddingY");
    m.sliderTrack = Dimension(t.components.slider.trackHeight.value_or(5), "slider.trackHeight");
    m.sliderThumb = Dimension(t.components.slider.thumbRadius.value_or(6), "slider.thumbRadius");
    m.sliderGrab = Dimension(t.components.slider.grabSize.value_or(12), "slider.grabSize");
    m.sliderValueGap = Dimension(t.components.slider.valueGap.value_or(t.spacing.sm), "slider.valueGap");
    m.sliderValuePadding =
        Dimension(t.components.slider.valuePadding.value_or(t.spacing.xxs), "slider.valuePadding");
    m.sliderValueBreakpoint =
        Dimension(t.components.slider.valueBreakpoint.value_or(100), "slider.valueBreakpoint");
    m.sliderMinimumWidth = Dimension(t.components.slider.minimumWidth.value_or(40), "slider.minimumWidth");
    m.sliderPreferredWidth =
        Dimension(t.components.slider.preferredWidth.value_or(m.fieldWidth), "slider.preferredWidth");
    m.sliderRadius = Dimension(t.components.slider.radius.value_or(t.radii.sm), "slider.radius");
    m.selectionPadding =
        Dimension(t.components.selection.padding.value_or(t.spacing.xxs), "selection.padding");
    m.selectionGap = Dimension(t.components.selection.gap.value_or(t.spacing.xxs), "selection.gap");
    m.selectionRadius = Dimension(t.components.selection.radius.value_or(t.radii.md), "selection.radius");
    m.selectionItemRadius =
        Dimension(t.components.selection.itemRadius.value_or(t.radii.sm), "selection.itemRadius");
    m.selectionItemPadding =
        Dimension(t.components.selection.itemPadding.value_or(t.spacing.sm), "selection.itemPadding");
    m.selectionMinimumWidth =
        Dimension(t.components.selection.minimumWidth.value_or(40), "selection.minimumWidth");
    m.tabGap = Dimension(t.components.tabs.gap.value_or(t.spacing.xxs), "tabs.gap");
    m.tabRadius = Dimension(t.components.tabs.radius.value_or(t.radii.sm), "tabs.radius");
    m.tabPadding = Dimension(t.components.tabs.padding.value_or(t.spacing.sm), "tabs.padding");
    m.tabContentGap = Dimension(t.components.tabs.contentGap.value_or(t.spacing.sm), "tabs.contentGap");
    m.tabIndicatorWidth = Dimension(t.components.tabs.indicatorWidth.value_or(2), "tabs.indicatorWidth");
    m.tablePaddingX = Dimension(t.components.table.paddingX.value_or(t.spacing.md), "table.paddingX");
    m.tablePaddingY = Dimension(t.components.table.paddingY.value_or(t.spacing.xs), "table.paddingY");
    m.tableRowHeight =
        Positive(t.components.table.rowHeight.value_or(m.control + 2 * m.tablePaddingY), "table.rowHeight");
    m.tableHeaderHeight = Positive(t.components.table.headerHeight.value_or(m.control + 2 * m.tablePaddingY),
                                   "table.headerHeight");
    m.tableSectionGap = Dimension(t.components.table.sectionGap.value_or(t.spacing.md), "table.sectionGap");
    m.collapseIndent = Dimension(t.components.collapse.indent.value_or(t.spacing.md), "collapse.indent");
    m.collapseGap = Dimension(t.components.collapse.gap.value_or(t.spacing.sm), "collapse.gap");
    m.collapseRadius = Dimension(t.components.collapse.radius.value_or(t.radii.sm), "collapse.radius");
    m.collapseLabelInset = Dimension(t.components.collapse.labelInset.value_or(32), "collapse.labelInset");
    m.collapseEndPadding = Dimension(t.components.collapse.endPadding.value_or(10), "collapse.endPadding");
    m.collapseIconInset =
        Dimension(t.components.collapse.iconInset.value_or(t.spacing.lg), "collapse.iconInset");
    m.progressTrack = Dimension(t.components.progress.trackHeight.value_or(8), "progress.trackHeight");
    m.progressValueGap =
        Dimension(t.components.progress.valueGap.value_or(t.spacing.xxs), "progress.valueGap");
    m.progressValuePadding =
        Dimension(t.components.progress.valuePadding.value_or(t.spacing.md), "progress.valuePadding");
    m.progressValueBreakpoint =
        Dimension(t.components.progress.valueBreakpoint.value_or(80), "progress.valueBreakpoint");
    m.colorMinimumWidth =
        Dimension(t.components.colorPicker.minimumWidth.value_or(160), "colorPicker.minimumWidth");
    m.colorPreferredWidth =
        Dimension(t.components.colorPicker.preferredWidth.value_or(300), "colorPicker.preferredWidth");
    m.colorChannelMinimum =
        Dimension(t.components.colorPicker.channelMinimum.value_or(64), "colorPicker.channelMinimum");
    m.colorBar = Dimension(t.components.colorPicker.barWidth.value_or(16), "colorPicker.barWidth");
    m.colorGap = Dimension(t.components.colorPicker.gap.value_or(t.spacing.sm), "colorPicker.gap");
    m.colorLabelGap =
        Dimension(t.components.colorPicker.labelGap.value_or(t.spacing.xxs), "colorPicker.labelGap");
    m.colorPreviewHeight =
        Dimension(t.components.colorPicker.previewHeight.value_or(24), "colorPicker.previewHeight");
    m.colorChecker = Dimension(t.components.colorPicker.checkerSize.value_or(std::max(1.f, t.spacing.xs)),
                               "colorPicker.checkerSize");
    m.popoverRadius = Dimension(t.components.popover.radius.value_or(t.radii.md), "popover.radius");
    m.popoverBoundary =
        Dimension(t.components.popover.boundaryPadding.value_or(t.spacing.sm), "popover.boundaryPadding");
    m.popoverPadding = Dimension(t.components.popover.padding.value_or(t.spacing.md), "popover.padding");
    m.tooltipPaddingX = Dimension(t.components.tooltip.paddingX.value_or(t.spacing.md), "tooltip.paddingX");
    m.tooltipPaddingY = Dimension(t.components.tooltip.paddingY.value_or((t.spacing.sm + t.spacing.md) / 2),
                                  "tooltip.paddingY");
    m.tooltipRadius = Dimension(t.components.tooltip.radius.value_or(t.radii.md), "tooltip.radius");
    m.tooltipBoundary =
        Dimension(t.components.tooltip.boundaryPadding.value_or(40), "tooltip.boundaryPadding");
    m.avatarBorder =
        Dimension(t.components.avatar.borderWidth.value_or(t.border.width), "avatar.borderWidth");
    m.avatarTextInset = Dimension(t.components.avatar.textInset.value_or(t.spacing.xxs), "avatar.textInset");
    m.tagMinimumWidth = Dimension(t.components.tag.minimumWidth.value_or(24), "tag.minimumWidth");
    m.tagHeight = Dimension(t.components.tag.height.value_or(22), "tag.height");
    m.tagPaddingX = Dimension(t.components.tag.paddingX.value_or(t.spacing.sm), "tag.paddingX");
    m.tagPaddingY = Dimension(t.components.tag.paddingY.value_or(3), "tag.paddingY");
    m.tagRadius = Dimension(t.components.tag.radius.value_or(t.radii.sm), "tag.radius");
    m.badgeDot = Dimension(t.components.badge.dotSize.value_or(8), "badge.dotSize");
    m.badgeHeight = Dimension(t.components.badge.height.value_or(18), "badge.height");
    m.badgePaddingX = Dimension(t.components.badge.paddingX.value_or(5), "badge.paddingX");
    m.badgePaddingY = Dimension(t.components.badge.paddingY.value_or(2), "badge.paddingY");
    m.dividerGap = Dimension(t.components.divider.gap.value_or(3), "divider.gap");
    m.choiceGroupGap = Dimension(t.components.choiceGroup.gap.value_or(t.spacing.md), "choiceGroup.gap");
    for (float value : {m.width,
                        m.height,
                        m.rail,
                        m.title,
                        m.control,
                        m.buttonHeight,
                        m.buttonMinimumWidth,
                        m.buttonPreferredWidth,
                        m.toggleWidth,
                        m.toggleTrackHeight,
                        m.toggleKnobRadius,
                        m.navigationItem,
                        m.choiceBox,
                        m.sliderTrack,
                        m.sliderThumb,
                        m.sliderGrab,
                        m.sliderMinimumWidth,
                        m.sliderPreferredWidth,
                        m.colorMinimumWidth,
                        m.colorPreferredWidth,
                        m.colorChannelMinimum,
                        m.colorBar,
                        m.colorChecker,
                        m.progressTrack,
                        m.tagHeight,
                        m.badgeHeight,
                        m.badgeDot})
        Positive(value, "component size");
    if (m.buttonPreferredWidth < m.buttonMinimumWidth || m.sliderPreferredWidth < m.sliderMinimumWidth ||
        m.colorPreferredWidth < m.colorMinimumWidth || m.toggleTrackHeight > m.toggleWidth ||
        m.toggleKnobRadius * 2 > m.toggleTrackHeight || m.sliderTrack > m.sliderThumb * 2 ||
        m.navigationMarkerHeight > m.navigationItem)
        throw std::invalid_argument("Inconsistent theme component dimensions");
    m.paginationItem =
        Positive(t.components.pagination.itemSize.value_or(m.buttonHeight), "pagination.itemSize");
    m.iconSize = Positive(t.components.icon.size.value_or(18), "icon.size");
    m.iconButtonSize = Positive(t.components.icon.buttonSize.value_or(m.buttonHeight), "icon.buttonSize");
    m.spinnerSize = Positive(t.components.spinner.size.value_or(20), "spinner.size");
    m.spinnerStroke = Dimension(t.components.spinner.stroke.value_or(t.border.iconWidth), "spinner.stroke");
    m.feedbackPadding = Dimension(t.components.feedback.padding.value_or(t.spacing.md), "feedback.padding");
    m.feedbackGap = Dimension(t.components.feedback.gap.value_or(t.spacing.sm), "feedback.gap");
    m.feedbackRadius = Dimension(t.components.feedback.radius.value_or(t.radii.md), "feedback.radius");
    m.paginationGap = Dimension(t.components.pagination.gap.value_or(t.spacing.xs), "pagination.gap");
    m.paginationRadius =
        Dimension(t.components.pagination.radius.value_or(m.elementRadius), "pagination.radius");
    m.paginationPaddingX =
        Dimension(t.components.pagination.paddingX.value_or(m.horizontalPadding), "pagination.paddingX");
    m.paginationJumperWidth =
        Positive(t.components.pagination.jumperWidth.value_or(64), "pagination.jumperWidth");
    m.messageWidth = Positive(t.components.message.width.value_or(360), "message.width");
    m.messagePadding = Dimension(t.components.message.padding.value_or(t.spacing.md), "message.padding");
    m.messageGap = Dimension(t.components.message.gap.value_or(t.spacing.sm), "message.gap");
    m.messageInset = Dimension(t.components.message.inset.value_or(t.spacing.lg), "message.inset");
    m.messageRadius = Dimension(t.components.message.radius.value_or(t.radii.md), "message.radius");
    m.messageIconSize =
        Dimension(t.components.message.iconSize.value_or(std::max(16.f, m.font)), "message.iconSize");
    m.messageIconGap = Dimension(t.components.message.iconGap.value_or(t.spacing.sm), "message.iconGap");
    m.dialogPadding = Dimension(t.components.dialog.padding.value_or(t.spacing.lg), "dialog.padding");
    m.dialogHeader = Dimension(t.components.dialog.headerHeight.value_or(40), "dialog.headerHeight");
    m.dialogFooter = Dimension(t.components.dialog.footerHeight.value_or(40), "dialog.footerHeight");
    m.dialogRadius = Dimension(t.components.dialog.radius.value_or(t.radii.lg), "dialog.radius");
    m.dialogGap = Dimension(t.components.dialog.sectionGap.value_or(t.spacing.sm), "dialog.sectionGap");
    c.accent = t.colors.accent.value_or(p.primary);
    c.shell = t.colors.shell.value_or(p.shell);
    c.body = t.colors.body.value_or(p.background);
    c.card = t.colors.card.value_or(p.surface);
    c.element = t.colors.element.value_or(p.control);
    c.border = t.colors.border.value_or(p.border);
    c.text = t.colors.text.value_or(p.text);
    c.muted = t.colors.muted.value_or(p.muted);
    c.hovered = t.colors.hovered.value_or(Mix(c.element, c.accent, 0.2f));
    c.pressed = t.colors.pressed.value_or(Mix(c.element, c.accent, 0.4f));
    c.primary = t.colors.primary.value_or(Mix(c.element, c.accent, 0.42f));
    c.primaryHovered = t.colors.primaryHovered.value_or(Mix(c.primary, c.accent, 0.3f));
    c.primaryPressed = t.colors.primaryPressed.value_or(Mix(c.primary, c.shell, 0.2f));
    c.toggleHovered = t.colors.toggleHovered.value_or(Mix(c.accent, meldra::Rgba8(255, 255, 255), 0.18f));
    c.togglePressed = t.colors.togglePressed.value_or(Mix(c.accent, c.shell, 0.18f));
    c.knob = t.colors.knob.value_or(p.onPrimary);
    c.success = t.colors.success.value_or(p.success);
    c.warning = t.colors.warning.value_or(p.warning);
    c.error = t.colors.error.value_or(p.danger);
    c.tooltipSurface = t.colors.tooltipSurface.value_or(Mix(c.card, c.accent, 0.13f));
    c.popoverSurface = t.colors.popoverSurface.value_or(Mix(c.card, c.accent, 0.04f));
    c.colorCheckerDark = t.colors.colorCheckerDark.value_or(p.checkerDark);
    c.colorCheckerLight = t.colors.colorCheckerLight.value_or(p.checkerLight);
    c.scrollbarTrack = t.colors.scrollbarTrack.value_or(Opacity(c.element, 140));
    c.scrollbarThumb = t.colors.scrollbarThumb.value_or(Opacity(Mix(c.border, c.accent, 0.45f), 210));
    c.scrollbarHovered = t.colors.scrollbarHovered.value_or(Opacity(Mix(c.border, c.accent, 0.85f), 240));
    c.scrollbarActive = t.colors.scrollbarActive.value_or(Mix(c.accent, meldra::Rgba8(255, 255, 255), 0.15f));
    c.navigationSelected = t.colors.navigationSelected.value_or(Mix(c.shell, c.accent, 0.2f));
    c.navigationHovered = t.colors.navigationHovered.value_or(Mix(c.shell, c.accent, 0.12f));
    c.navigationPressed = t.colors.navigationPressed.value_or(Mix(c.shell, c.accent, 0.28f));
    c.frameHovered = t.colors.frameHovered.value_or(Mix(c.element, c.accent, 0.1f));
    c.frameActive = t.colors.frameActive.value_or(Mix(c.element, c.accent, 0.16f));
    c.focus = t.colors.focus.value_or(c.accent);
    c.messageSurface = t.colors.messageSurface.value_or(c.card);
    c.loadingBackdrop = t.colors.loadingBackdrop.value_or(Opacity(c.card, 230));
    c.dialogSurface = t.colors.dialogSurface.value_or(c.card);
    c.dialogBackdrop = t.colors.dialogBackdrop.value_or(meldra::Rgba8(0, 0, 0, 140));
    c.onPrimary = t.colors.onPrimary.value_or(p.onPrimary);
    c.selected = t.colors.selected.value_or(Mix(c.element, c.accent, 0.42f));
    c.selectedHovered = t.colors.selectedHovered.value_or(Mix(c.selected, c.accent, 0.3f));
    c.selectedPressed = t.colors.selectedPressed.value_or(Mix(c.selected, c.shell, 0.2f));
    c.selectedBorder = t.colors.selectedBorder.value_or(c.accent);
    c.textSelection = t.colors.textSelection.value_or(c.selected);
    c.avatarSurface = t.colors.avatarSurface.value_or(Mix(c.element, c.accent, 0.15f));
    c.avatarBorder = t.colors.avatarBorder.value_or(Mix(c.border, c.accent, 0.3f));
    const auto status = [&](const TonalColors &overrides, meldra::Color tone) {
        return StatusTone{overrides.surface.value_or(Mix(c.card, tone, 0.12f)),
                          overrides.border.value_or(Mix(c.border, tone, 0.4f)),
                          overrides.surface.value_or(Mix(c.messageSurface, tone, 0.12f))};
    };
    c.neutralTone = status(t.colors.status.neutral, c.muted);
    c.primaryTone = status(t.colors.status.primary, c.accent);
    c.successTone = status(t.colors.status.success, c.success);
    c.warningTone = status(t.colors.status.warning, c.warning);
    c.errorTone = status(t.colors.status.error, c.error);
    return result;
}
} // namespace violet_ui::style
