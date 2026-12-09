#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <violet_ui/Menu.h>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <violet_ui/components/FormItem.h>
#include <violet_ui/containers/Card.h>
#include <violet_ui/widgets/Switch.h>
#include <meldra/demo/Host.h>
#include <meldra/graphics/Canvas.h>

namespace
{
using meldra::Color;
using meldra::Rgba8;
using meldra::Vec2;
using meldra::graphics::Canvas;

struct SceneSettings
{
    bool figures = true;
    bool names = true;
    bool distances = true;
    bool nameBackground = true;
    bool healthBars = true;
    bool horizon = true;
    bool sceneCaption = true;
};
enum class Action { Walk, Run, Idle, Crouch, Wave };
struct Person
{
    const char *name;
    int distance;
    Action action;
    float x, ground, height, speed, phase, health;
    Color color;
};

constexpr std::array people{
    Person{"Scout", 65, Action::Walk, 0.22f, 0.42f, 0.10f, 0.55f, 0.1f, 0.72f, Rgba8(151, 201, 255)},
    Person{"Watcher", 50, Action::Idle, 0.70f, 0.46f, 0.13f, 0.15f, 1.7f, 0.91f, Rgba8(192, 174, 255)},
    Person{"Runner", 32, Action::Run, 0.43f, 0.62f, 0.19f, 1.35f, 2.2f, 0.56f, Rgba8(255, 193, 116)},
    Person{"Croucher", 25, Action::Crouch, 0.81f, 0.70f, 0.22f, 0.33f, 4.0f, 0.80f, Rgba8(152, 232, 190)},
    Person{"Waving", 16, Action::Wave, 0.23f, 0.87f, 0.29f, 0.26f, 3.4f, 0.98f, Rgba8(255, 164, 186)},
    Person{"Walker", 10, Action::Walk, 0.63f, 0.93f, 0.35f, 0.72f, 0.8f, 0.67f, Rgba8(234, 237, 255)},
};

void DrawPerson(Canvas &canvas, const Person &person, Vec2 size, float time, const SceneSettings &settings)
{
    const float height = person.height * size.y;
    const float motion = time * person.speed + person.phase;
    const float x = size.x * (person.x + 0.09f * std::sin(motion * 0.45f));
    const float ground = size.y * person.ground;
    const float gait = std::sin(motion * (person.action == Action::Run ? 8.f : 5.f));
    const float bounce = (person.action == Action::Walk || person.action == Action::Run)
                             ? std::abs(gait) * height * 0.025f : 0.f;
    const bool crouching = person.action == Action::Crouch;
    const float bodyHeight = crouching ? 0.72f : 1.f;
    const auto point = [&](float dx, float dy) -> Vec2 {
        return {x + dx * height, ground - bounce - dy * height};
    };
    const float thickness = std::clamp(height * 0.025f, 1.5f, 5.f);
    const Vec2 head = point(0, bodyHeight - 0.09f);
    const Vec2 shoulder = point(0, bodyHeight - 0.20f);
    const Vec2 hip = point(0, bodyHeight - 0.55f);
    const float stride = (person.action == Action::Walk || person.action == Action::Run) ? gait : 0.f;
    const float spread = person.action == Action::Run ? 0.30f : 0.18f;
    const Vec2 leftFoot = point(-0.12f + stride * spread, 0);
    const Vec2 rightFoot = point(0.12f - stride * spread, 0);
    const Vec2 leftKnee = point(crouching ? -0.23f : -0.06f + stride * spread * 0.55f,
                                crouching ? 0.16f : 0.24f);
    const Vec2 rightKnee = point(crouching ? 0.23f : 0.06f - stride * spread * 0.55f,
                                 crouching ? 0.16f : 0.24f);
    if (settings.figures)
    {
        canvas.AddCircle(head, height * 0.075f, person.color, 0, thickness);
        canvas.AddLine(shoulder, hip, person.color, thickness);
        canvas.AddLine(hip, leftKnee, person.color, thickness);
        canvas.AddLine(leftKnee, leftFoot, person.color, thickness);
        canvas.AddLine(hip, rightKnee, person.color, thickness);
        canvas.AddLine(rightKnee, rightFoot, person.color, thickness);
        canvas.AddLine(shoulder, point(-0.20f - stride * 0.12f, bodyHeight - 0.46f), person.color, thickness);
        const Vec2 rightHand = person.action == Action::Wave
            ? point(0.22f + 0.04f * std::sin(time * 4.f), bodyHeight + 0.02f)
            : point(0.20f + stride * 0.12f, bodyHeight - 0.46f);
        canvas.AddLine(shoulder, rightHand, person.color, thickness);
    }

    const float top = ground - bounce - height * bodyHeight;
    const float barHeight = height * bodyHeight;
    const float barWidth = std::clamp(height * 0.035f, 3.f, 8.f);
    const float barX = x - height * 0.32f;
    if (settings.healthBars)
    {
        canvas.AddRectFilled({barX, top}, {barX + barWidth, top + barHeight}, Rgba8(30, 35, 48, 230), 2.f);
        canvas.AddRectFilled({barX + 1, top + barHeight * (1.f - person.health)},
                             {barX + barWidth - 1, top + barHeight - 1}, Rgba8(91, 222, 147), 1.f);
    }
    if (settings.names || settings.distances)
    {
        char label[128];
        if (settings.names && settings.distances)
            std::snprintf(label, sizeof(label), "%s / %dm", person.name, person.distance);
        else if (settings.names)
            std::snprintf(label, sizeof(label), "%s", person.name);
        else
            std::snprintf(label, sizeof(label), "%dm", person.distance);
        const Vec2 labelSize = canvas.MeasureText(label);
        const Vec2 labelPosition{x - labelSize.x * 0.5f, top - labelSize.y - 7.f};
        if (settings.nameBackground)
            canvas.AddRectFilled({labelPosition.x - 5.f, labelPosition.y - 2.f},
                                 {labelPosition.x + labelSize.x + 5.f, labelPosition.y + labelSize.y + 2.f},
                                 Rgba8(8, 12, 20, 195), 3.f);
        canvas.AddText(labelPosition, Rgba8(239, 242, 255), label);
    }
}

void DrawScene(const meldra::demo::Frame &frame, float time, const SceneSettings &settings)
{
    auto canvas = frame.runtime.BackgroundCanvas();
    const Vec2 size = frame.display.clientSizePx;
    canvas.AddRectGradient({0, 0}, size, Rgba8(19, 26, 42), Rgba8(19, 26, 42),
                           Rgba8(39, 51, 59), Rgba8(39, 51, 59));
    if (settings.horizon)
        canvas.AddLine({0, size.y * 0.34f}, {size.x, size.y * 0.34f}, Rgba8(93, 113, 130, 100), 1.f);
    if (settings.sceneCaption)
    {
        canvas.AddText({24, 20}, Rgba8(235, 239, 249), "Canvas drawing test");
        canvas.AddText({24, 40}, Rgba8(153, 170, 189), "Different speeds, actions and distances | Resize the window to test scaling");
    }
    char fps[32];
    std::snprintf(fps, sizeof(fps), "FPS: %.1f", frame.runtime.FrameRate());
    canvas.AddText({24, 60}, Rgba8(235, 239, 249), fps);
    for (const auto &person : people)
        DrawPerson(canvas, person, size, time, settings);
}
void DrawSettings(violet_ui::Context &ui, SceneSettings &settings)
{
    const auto available = ui.Runtime().Draw().AvailablePx();
    const meldra::Vec2 size{ui.Scale().Lu(available.x), ui.Scale().Lu(available.y)};
    violet_ui::Card(ui, "canvas-settings", "画布内容", size, [&] {
        violet_ui::Form(ui, "display-options", {}, [&](violet_ui::FormContext &form) {
            const auto item = [&](const char *id, const char *label, bool &value) {
                violet_ui::FormItem(form, id, label, [&](float) { violet_ui::Switch(ui, "value", value); });
            };
            item("figures", "人物", settings.figures);
            item("names", "名字", settings.names);
            item("distances", "距离", settings.distances);
            item("name-background", "文字背景", settings.nameBackground);
            item("health", "血条", settings.healthBars);
            item("horizon", "地平线", settings.horizon);
            item("caption", "场景说明", settings.sceneCaption);
        });
    });
}
} // namespace

int main(int argc, char **argv)
{
    const auto start = std::chrono::steady_clock::now();
    const auto executableDirectory = std::filesystem::absolute(argv[0]).parent_path();
    SceneSettings settings;
    violet_ui::MenuState menu;
    std::unique_ptr<violet_ui::Context> ui;
    bool menuVisible = true;
    bool insertDown = false;
    constexpr std::array pages{
        violet_ui::Page{"canvas-test", "画布测试", "控制画布演示内容", violet_ui::IconName::Grid}};
    return meldra::demo::Run(argc, argv, L"VioletUI / Canvas drawing test",
        {.initialize = [&](meldra::Runtime &runtime) {
            std::ifstream file(executableDirectory / "assets/NotoSansSC-Regular.otf", std::ios::binary | std::ios::ate);
            if (!file)
                throw std::runtime_error("Bundled font is missing");
            const auto size = static_cast<size_t>(file.tellg());
            std::vector<std::byte> font(size);
            file.seekg(0);
            file.read(reinterpret_cast<char *>(font.data()), static_cast<std::streamsize>(size));
            if (!file)
                throw std::runtime_error("Cannot read bundled font");
            ui = std::make_unique<violet_ui::Context>(runtime, runtime.AddFont(font));
        },
         .draw = [&](const meldra::demo::Frame &frame) {
            const auto input = frame.runtime.InputState();
            const bool insert = input.Down(meldra::input::Key::Insert);
            if (input.focused && !input.bindingInputBlocked && !input.textEditing && insert && !insertDown &&
                !frame.smokeTest)
                menuVisible = !menuVisible;
            insertDown = insert;
            if (menuVisible)
                violet_ui::DrawMenu(*ui, "canvas-demo", pages, menu, frame.display,
                    [&](violet_ui::Context &context, int) { DrawSettings(context, settings); },
                    {.footerText = "Insert / 显示或隐藏", .pageScroll = false});
            const float seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();
            DrawScene(frame, seconds, settings);
        },
         .shutdown = [&] { ui.reset(); }});
}
