// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <functional>

#include "base/i18n.h"
#include "cutefish/appearance/appearance.h"
#include "ui/icon.h"
#include "ui/layout.h"
#include "ui/cell_layout.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/card.h"
#include "widgets/imageselectionitem.h"
#include "widgets/listrow.h"
#include "widgets/metrics.h"
#include "widgets/picture.h"
#include "widgets/rowicon.h"
#include "widgets/sections.h"
#include "window/page.h"
#include "window/pagelist.h"
#include "window/settingswindow.h"

using namespace cutefish::ui;
using cutefish::appearance::Appearance;
using cutefish::i18n::tr;

namespace settings {

namespace {

constexpr std::array<Color, 7> kAccentColors = {accent::blue, accent::red, accent::green, accent::purple,
                                                accent::pink, accent::orange, accent::grey};


Color hslToColor(double hueDeg, double sat = 0.82, double light = 0.52)
{
    const double h = std::fmod(std::fmod(hueDeg, 360.0) + 360.0, 360.0);
    const double s = std::clamp(sat, 0.0, 1.0);
    const double l = std::clamp(light, 0.0, 1.0);
    const double c = (1.0 - std::fabs(2.0 * l - 1.0)) * s;
    const double x = c * (1.0 - std::fabs(std::fmod(h / 60.0, 2.0) - 1.0));
    const double m = l - c / 2.0;
    double r = 0, g = 0, b = 0;
    if (h < 60.0) {
        r = c; g = x; b = 0;
    } else if (h < 120.0) {
        r = x; g = c; b = 0;
    } else if (h < 180.0) {
        r = 0; g = c; b = x;
    } else if (h < 240.0) {
        r = 0; g = x; b = c;
    } else if (h < 300.0) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }
    const uint32_t rb = uint32_t(std::lround(std::clamp(r + m, 0.0, 1.0) * 255.0));
    const uint32_t gb = uint32_t(std::lround(std::clamp(g + m, 0.0, 1.0) * 255.0));
    const uint32_t bb = uint32_t(std::lround(std::clamp(b + m, 0.0, 1.0) * 255.0));
    return Color::rgb((rb << 16) | (gb << 8) | bb);
}

struct HslValues
{
    double hueDeg = 216.0;
    double sat = 0.82;
    double light = 0.52;
};

HslValues colorToHsl(Color color)
{
    const double r = color.r / 255.0;
    const double g = color.g / 255.0;
    const double b = color.b / 255.0;
    const double maxC = std::max({r, g, b});
    const double minC = std::min({r, g, b});
    const double delta = maxC - minC;
    const double l = (maxC + minC) / 2.0;
    if (delta < 1e-6)
        return {216.0, 0.0, l};
    const double s = delta / (1.0 - std::fabs(2.0 * l - 1.0));
    double h = 0.0;
    if (maxC == r)
        h = std::fmod((g - b) / delta, 6.0);
    else if (maxC == g)
        h = ((b - r) / delta) + 2.0;
    else
        h = ((r - g) / delta) + 4.0;
    h *= 60.0;
    if (h < 0.0)
        h += 360.0;
    return {h, std::clamp(s, 0.0, 1.0), std::clamp(l, 0.0, 1.0)};
}

constexpr double kMinAccentLightness = 0.24;
constexpr double kMaxAccentLightness = 0.84;

std::string colorToHex(Color color)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "#%02x%02x%02x", color.r, color.g, color.b);
    return buf;
}

std::string encodeCustomAccent(Color iconColor, bool darkMode)
{
    const HslValues hsl = colorToHsl(iconColor);
    const double maxUiLight = darkMode ? 0.76 : 0.54;
    const Color uiColor = hsl.light > maxUiLight
            ? hslToColor(hsl.hueDeg, hsl.sat, maxUiLight)
            : iconColor;
    return colorToHex(uiColor) + ":" + colorToHex(iconColor);
}

Color parseIconShadeFromCustom(const std::string& raw, Color fallback)
{
    const size_t colon = raw.find(':');
    const std::string hex = (colon != std::string::npos) ? raw.substr(colon + 1) : raw;
    if (hex.size() != 7 || hex.front() != '#')
        return fallback;
    uint32_t rgb = 0;
    for (size_t i = 1; i < 7; ++i) {
        const char ch = hex[i];
        uint32_t v = 0;
        if (ch >= '0' && ch <= '9') v = uint32_t(ch - '0');
        else if (ch >= 'a' && ch <= 'f') v = uint32_t(ch - 'a' + 10);
        else if (ch >= 'A' && ch <= 'F') v = uint32_t(ch - 'A' + 10);
        else return fallback;
        rgb = (rgb << 4) | v;
    }
    return Color::rgb(rgb);
}

class AccentColorSlider : public View
{
public:
    AccentColorSlider() = default;

    void setColor(Color color)
    {
        if (m_pressed)
            return;
        const HslValues hsl = colorToHsl(color);
        if (hsl.sat > 0.05)
            m_hueDeg = hsl.hueDeg;
        m_lightness = std::clamp(hsl.light, kMinAccentLightness, kMaxAccentLightness);
        m_color = color;
        m_position = std::clamp(m_hueDeg / 360.0, 0.0, 1.0);
        requestPaint();
    }

    SizeF sizeHint() const override { return {200, 32}; }
    bool acceptsPointer() const override { return true; }

    std::function<void(Color)> onColorPicked;

protected:
    void paint(Painter& painter) override
    {
        const RectF bounds = localRect();
        constexpr double trackHeight = 14.0;
        constexpr double handleDiameter = 24.0;
        const double pad = handleDiameter / 2.0;
        const RectF track{bounds.x + pad, bounds.y + (bounds.height - trackHeight) / 2.0,
                          std::max(1.0, bounds.width - 2.0 * pad), trackHeight};

        const LinearGradient spectrum{
            {track.x, track.y},
            {track.right(), track.y},
            {
                {0.0 / 6.0, hslToColor(0.0, 0.82, m_lightness)},
                {1.0 / 6.0, hslToColor(60.0, 0.82, m_lightness)},
                {2.0 / 6.0, hslToColor(120.0, 0.82, m_lightness)},
                {3.0 / 6.0, hslToColor(180.0, 0.82, m_lightness)},
                {4.0 / 6.0, hslToColor(240.0, 0.82, m_lightness)},
                {5.0 / 6.0, hslToColor(300.0, 0.82, m_lightness)},
                {6.0 / 6.0, hslToColor(360.0, 0.82, m_lightness)},
            },
        };
        painter.fillRoundedRect(track, trackHeight / 2.0, spectrum);
        painter.strokeRoundedRect(track, trackHeight / 2.0, Color::rgb(0x000000).withAlpha(0.14), 1);

        const double cx = track.x + m_position * track.width;
        const double cy = bounds.y + bounds.height / 2.0;
        const RectF handle{cx - pad, cy - pad, handleDiameter, handleDiameter};
        painter.drawShadow(handle, pad, 3.0, Color::rgb(0x000000).withAlpha(0.28), {0, 1});
        painter.drawSmoothRectangle(handle, pad, Color::rgb(0xFFFFFF), 1.5, Color::rgb(0x000000).withAlpha(0.12));
        painter.fillEllipse(handle.shrunk(Margins::all(4.5)), m_color);
    }

    void pointerPress(const PointerEvent& event) override
    {
        if (event.button != MouseButton::Left)
            return;
        m_pressed = true;
        updateFromX(event.position.x);
    }

    void pointerMove(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        updateFromX(event.position.x);
    }

    void pointerRelease(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        updateFromX(event.position.x);
        m_pressed = false;
        requestPaint();
    }

private:
    void updateFromX(double x)
    {
        constexpr double pad = 12.0;
        const double usable = std::max(1.0, geometry().width - 2.0 * pad);
        m_position = std::clamp((x - pad) / usable, 0.0, 1.0);
        m_hueDeg = m_position * 360.0;
        m_color = hslToColor(m_hueDeg, 0.82, m_lightness);
        requestPaint();
        if (onColorPicked)
            onColorPicked(m_color);
    }

    double m_position = 0.6;
    double m_hueDeg = 216.0;
    double m_lightness = 0.52;
    Color m_color = accent::blue;
    bool m_pressed = false;
};

class AccentLightnessSlider : public View
{
public:
    AccentLightnessSlider() = default;

    void setColor(Color color)
    {
        if (m_pressed)
            return;
        const HslValues hsl = colorToHsl(color);
        if (hsl.sat > 0.05)
            m_hueDeg = hsl.hueDeg;
        m_sat = hsl.sat > 0.05 ? std::clamp(hsl.sat, 0.25, 0.95) : 0.82;
        const double clampedL = std::clamp(hsl.light, kMinAccentLightness, kMaxAccentLightness);
        m_position = (clampedL - kMinAccentLightness) / (kMaxAccentLightness - kMinAccentLightness);
        m_color = color;
        requestPaint();
    }

    SizeF sizeHint() const override { return {200, 32}; }
    bool acceptsPointer() const override { return true; }

    std::function<void(Color)> onColorPicked;

protected:
    void paint(Painter& painter) override
    {
        const RectF bounds = localRect();
        constexpr double trackHeight = 14.0;
        constexpr double handleDiameter = 24.0;
        const double pad = handleDiameter / 2.0;
        const RectF track{bounds.x + pad, bounds.y + (bounds.height - trackHeight) / 2.0,
                          std::max(1.0, bounds.width - 2.0 * pad), trackHeight};

        const LinearGradient shades{
            {track.x, track.y},
            {track.right(), track.y},
            {
                {0.0, hslToColor(m_hueDeg, m_sat, kMinAccentLightness)},
                {0.5, hslToColor(m_hueDeg, m_sat, (kMinAccentLightness + kMaxAccentLightness) * 0.5)},
                {1.0, hslToColor(m_hueDeg, m_sat, kMaxAccentLightness)},
            },
        };
        painter.fillRoundedRect(track, trackHeight / 2.0, shades);
        painter.strokeRoundedRect(track, trackHeight / 2.0, Color::rgb(0x000000).withAlpha(0.14), 1);

        const double cx = track.x + m_position * track.width;
        const double cy = bounds.y + bounds.height / 2.0;
        const RectF handle{cx - pad, cy - pad, handleDiameter, handleDiameter};
        painter.drawShadow(handle, pad, 3.0, Color::rgb(0x000000).withAlpha(0.28), {0, 1});
        painter.drawSmoothRectangle(handle, pad, Color::rgb(0xFFFFFF), 1.5, Color::rgb(0x000000).withAlpha(0.12));
        painter.fillEllipse(handle.shrunk(Margins::all(4.5)), m_color);
    }

    void pointerPress(const PointerEvent& event) override
    {
        if (event.button != MouseButton::Left)
            return;
        m_pressed = true;
        updateFromX(event.position.x);
    }

    void pointerMove(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        updateFromX(event.position.x);
    }

    void pointerRelease(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        updateFromX(event.position.x);
        m_pressed = false;
        requestPaint();
    }

private:
    void updateFromX(double x)
    {
        constexpr double pad = 12.0;
        const double usable = std::max(1.0, geometry().width - 2.0 * pad);
        m_position = std::clamp((x - pad) / usable, 0.0, 1.0);
        const double light = kMinAccentLightness + m_position * (kMaxAccentLightness - kMinAccentLightness);
        m_color = hslToColor(m_hueDeg, m_sat, light);
        requestPaint();
        if (onColorPicked)
            onColorPicked(m_color);
    }

    double m_position = 0.47;
    double m_hueDeg = 216.0;
    double m_sat = 0.82;
    Color m_color = accent::blue;
    bool m_pressed = false;
};

// Children at their preferred sizes, left to right, with as much of the
// spacing as the width leaves, down to the minimum.
class FittingRow : public View
{
public:
    FittingRow(double spacing, double minimumSpacing)
        : m_spacing(spacing)
        , m_minimumSpacing(minimumSpacing)
    {
    }

    SizeF sizeHint() const override { return {childrenWidth() + gaps() * m_spacing, childrenHeight()}; }
    double heightForWidth(double) const override { return childrenHeight(); }
    double minimumWidth() const { return childrenWidth() + gaps() * m_minimumSpacing; }

protected:
    void layout() override
    {
        const double fitted = gaps() > 0 ? (geometry().width - childrenWidth()) / gaps() : 0;
        const double spacing = std::clamp(fitted, m_minimumSpacing, m_spacing);
        double x = 0;
        for (const auto& child : children()) {
            const SizeF size = child->sizeHint();
            child->setGeometry({std::round(x), 0, size.width, size.height});
            x += size.width + spacing;
        }
    }

private:
    double childrenWidth() const
    {
        double width = 0;
        for (const auto& child : children())
            width += child->sizeHint().width;
        return width;
    }

    double childrenHeight() const
    {
        double height = 0;
        for (const auto& child : children())
            height = std::max(height, child->sizeHint().height);
        return height;
    }

    double gaps() const { return children().empty() ? 0 : double(children().size() - 1); }

    double m_spacing;
    double m_minimumSpacing;
};

// One accent colour: a dot, ringed in its own colour while chosen or pressed.
// The dot is a parallel curve of the ring, so both snap to the same circle
// and the gap is even all round.
class AccentSwatch : public View
{
public:
    explicit AccentSwatch(Color color)
        : m_color(color)
    {
        m_check = addChild<Icon>("check");
    }

    void setChecked(bool checked)
    {
        if (checked == m_checked)
            return;
        m_checked = checked;
        requestLayout();
        requestPaint();
    }

    // The ring sits smallSpacing inside the cell, the dot as much inside the ring.
    SizeF sizeHint() const override
    {
        const double side = 30 + Theme::current().largeSpacing * 2;
        return {side, side};
    }
    bool acceptsPointer() const override { return true; }

    std::function<void()> onClicked;

protected:
    void layout() override
    {
        const Theme& theme = Theme::current();
        const RectF dot = localRect().shrunk(Margins::all(2 * theme.smallSpacing));
        const double size = dot.height * 0.6;
        m_check->setSize(size);
        m_check->setColor(theme.highlightedText);
        m_check->setVisible(m_checked);
        m_check->setGeometry({dot.x + (dot.width - size) / 2, dot.y + (dot.height - size) / 2, size, size});
    }

    void paint(Painter& painter) override
    {
        const Theme& theme = Theme::current();
        const RectF ring = localRect().shrunk(Margins::all(theme.smallSpacing));
        const RoundedShape circle{ring.width / 2, 0, Corners::Circular};
        if (m_checked || m_pressed)
            painter.drawRoundedRect(ring, circle, Color{0, 0, 0, 0}, 3, m_color.withAlpha(m_pressed ? 0.6 : 0.4));
        painter.drawRoundedRect(ring.shrunk(Margins::all(theme.smallSpacing)),
                                {circle.radius, theme.smallSpacing, Corners::Circular}, m_color);
    }

    void pointerPress(const PointerEvent& event) override
    {
        if (event.button != MouseButton::Left)
            return;
        m_pressed = true;
        requestPaint();
    }

    void pointerRelease(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        m_pressed = false;
        requestPaint();
        if (localRect().contains(event.position) && onClicked)
            onClicked();
    }

private:
    Color m_color;
    Icon* m_check;
    bool m_checked = false;
    bool m_pressed = false;
};

class AppearancePage : public Page
{
public:
    explicit AppearancePage(SettingsWindow& window)
        : Page(window, tr("Appearance"))
    {
        Section* modes = content()->addChild<Section>(tr("Appearance"));
        Card* modeCard = modes->addChild<Card>();
        FittingRow* tiles = modeCard->addChild<FittingRow>(metrics::tileSpacing, metrics::xxs);
        // The 100x68 artwork at its own size inside the 4px inset.
        const SizeF preview{108, 76};
        m_light = tiles->addChild<ImageSelectionItem>(dataPath("images/light_mode.svg"), tr("Light"), preview);
        m_light->onClicked = [this] { chooseDarkMode(false); };
        m_dark = tiles->addChild<ImageSelectionItem>(dataPath("images/dark_mode.svg"), tr("Dark"), preview);
        m_dark->onClicked = [this] { chooseDarkMode(true); };
        m_auto = tiles->addChild<ImageSelectionItem>(dataPath("images/auto_mode.svg"), tr("Auto"), preview);
        m_auto->onClicked = [this] { m_appearance.setDarkModeSchedule(Appearance::SunsetToSunrise); };

        Section* accents = content()->addChild<Section>(tr("Accent color"));
        Card* accentCard = accents->addChild<Card>();
        // The ring sits smallSpacing inside its cell; it, like a preview's
        // selection ring, starts on the text column, and the last one ends
        // on it at the narrowest, the cells overlapping in their margins.
        const double ringMargin = Theme::current().smallSpacing;
        FittingRow* swatches = accentCard->addChild<FittingRow>(0, -ringMargin);
        for (size_t i = 0; i < kAccentColors.size(); ++i) {
            AccentSwatch* swatch = swatches->addChild<AccentSwatch>(kAccentColors[i]);
            swatch->onClicked = [this, i] {
                if (m_appearance.autoAccentFromWallpaper())
                    m_appearance.setAutoAccentFromWallpaper(false);
                m_appearance.setAccentColor(int(i));
            };
            m_swatches.push_back(swatch);
        }
        LayoutHints swatchHints{.fillWidth = true, .minimumWidth = swatches->minimumWidth()};
        swatchHints.margins.left = -ringMargin;
        swatchHints.margins.right = -ringMargin;
        swatches->setLayoutHints(swatchHints);

        m_colorSlider = accentCard->addChild<AccentColorSlider>();
m_colorSlider->onColorPicked = [this](Color picked) {
if (m_appearance.autoAccentFromWallpaper())
m_appearance.setAutoAccentFromWallpaper(false);
m_appearance.setCustomAccentColor(encodeCustomAccent(picked, Theme::current().darkMode));
};
m_colorSlider->setLayoutHints({.fillWidth = true});
m_lightnessSlider = accentCard->addChild<AccentLightnessSlider>();
m_lightnessSlider->onColorPicked = [this](Color picked) {
if (m_appearance.autoAccentFromWallpaper())
m_appearance.setAutoAccentFromWallpaper(false);
m_appearance.setCustomAccentColor(encodeCustomAccent(picked, Theme::current().darkMode));
};
m_lightnessSlider->setLayoutHints({.fillWidth = true});
        tiles->setLayoutHints({.fillWidth = true, .minimumWidth = tiles->minimumWidth()});

        Card* transparency = content()->addChild<Card>(Card::Style::List);
        m_autoAccent = transparency->addChild<SwitchRow>(tr("Auto Accent from Wallpaper"));
        m_autoAccent->onToggled = [this](bool checked) { m_appearance.setAutoAccentFromWallpaper(checked); };
        m_tintedIcons = transparency->addChild<SwitchRow>(tr("Tinted Icons"));
        m_tintedIcons->onToggled = [this](bool checked) { m_appearance.setTintedIcons(checked); };
        m_reduceTransparency = transparency->addChild<SwitchRow>(tr("Reduce Transparency"));
        m_reduceTransparency->onToggled = [this](bool checked) { m_appearance.setReduceTransparency(checked); };
        m_coloredWindowControls = transparency->addChild<SwitchRow>(tr("Colored Window Buttons"));
        m_coloredWindowControls->onToggled = [this](bool checked) { m_appearance.setColoredWindowControls(checked); };

        Card* links = content()->addChild<Card>(Card::Style::List);
        const std::array<std::tuple<const char*, const char*, Color, const char*>, 3> pages = {
                std::tuple{tr("Fonts"), "fonts.svg", Color::rgb(0xFE8433), "fonts"},
                {tr("Icon Theme"), "icontheme.svg", Color::rgb(0x2EC347), "icontheme"},
                {tr("Cursor Style"), "cursor.svg", Color::rgb(0x3385FF), "cursortheme"}};
        for (const auto& [title, icon, tint, id] : pages) {
            NavigationItem* item = links->addChild<NavigationItem>(title);
            item->setLeading<RowIcon>(icon, tint);
            const std::string page = id;
            item->onClicked = [&window, page] { window.pushPage(page); };
        }

        m_subscription = m_appearance.changed.connect([this] { update(); });
        update();
    }

protected:
    void layout() override
    {
        // The theme follows the service too; its colours decide the checks.
        update();
        Page::layout();
    }

private:
    bool autoDarkMode() const { return m_appearance.darkModeSchedule() == Appearance::SunsetToSunrise; }

    void chooseDarkMode(bool dark)
    {
        m_appearance.setDarkModeSchedule(Appearance::Never);
        m_appearance.setDarkMode(dark);
    }

    void update()
    {
        const Theme& theme = Theme::current();
        const bool automatic = autoDarkMode();
        m_light->setChecked(!automatic && !theme.darkMode);
        m_dark->setChecked(!automatic && theme.darkMode);
        m_auto->setChecked(automatic);
        for (size_t i = 0; i < m_swatches.size(); ++i)
            m_swatches[i]->setChecked(theme.highlight == kAccentColors[i]);
        const Color sliderColor = parseIconShadeFromCustom(m_appearance.customAccentColor(), theme.highlight);
        m_colorSlider->setColor(sliderColor);
        m_lightnessSlider->setColor(sliderColor);
        m_autoAccent->setChecked(m_appearance.autoAccentFromWallpaper());
        m_tintedIcons->setChecked(m_appearance.tintedIcons());
        m_reduceTransparency->setChecked(m_appearance.reduceTransparency());
        m_coloredWindowControls->setChecked(m_appearance.coloredWindowControls());
    }

    Appearance m_appearance;
    cutefish::base::Subscription m_subscription;
    ImageSelectionItem* m_light;
    ImageSelectionItem* m_dark;
    ImageSelectionItem* m_auto;
    std::vector<AccentSwatch*> m_swatches;
    AccentColorSlider* m_colorSlider;
    AccentLightnessSlider* m_lightnessSlider;
    SwitchRow* m_autoAccent;
    SwitchRow* m_tintedIcons;
    SwitchRow* m_reduceTransparency;
    SwitchRow* m_coloredWindowControls;
};

} // namespace

static const PageRegistration registration("appearance", [](SettingsWindow& window) -> std::unique_ptr<Page> {
    return std::make_unique<AppearancePage>(window);
});

} // namespace settings
