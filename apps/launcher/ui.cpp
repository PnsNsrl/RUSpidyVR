#include "ui.hpp"
#include "imgui_internal.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string_view>

namespace launcher {
namespace {

// Segoe MDL2 Assets / Segoe Fluent Icons glyphs.
constexpr const char* kHeart = "\xEE\xAD\x92";
constexpr const char* kPlay = "\xEE\x9D\xA8";
constexpr const char* kStop = "\xEE\x9C\x9A";
constexpr const char* kFolder = "\xEE\xA2\xB7";
constexpr const char* kFolderOpen = "\xEE\xA0\xB8";
constexpr const char* kRefresh = "\xEE\x9C\xAC";
constexpr const char* kCopy = "\xEE\xA3\x88";
constexpr const char* kOpen = "\xEE\xA2\xA7";
constexpr const char* kShortcut = "\xEE\x9C\x9B";

// The header and the tab bar, before DPI scaling.
constexpr float kHeaderHeight = 94, kTabsHeight = 50;
// The lean of the print's swipes and colour fields: tan 12 degrees.
constexpr float kLean = 0.2126f;

struct Rgb {
    int r, g, b;
};
// Spidy's print, the style of its videos and README, toned down for a window looked at a while: the night
// ground and surfaces lifted from it, paper, and the plates kept small. Red is the brand and the one thing to
// do; yellow the narrator and what needs a look; cyan what is fine; violet what is switched on; cyan and
// magenta the misprint. The hands' blue and orange stay the headset's.
constexpr Rgb kGround{13, 11, 28}, kSurface{23, 20, 44}, kSurfaceHigh{33, 29, 61}, kSurfaceHover{45, 39, 82},
    kLine{52, 45, 96}, kWell{15, 13, 31}, kDots{36, 30, 78}, kDotsStrong{48, 38, 104}, kWarmDots{62, 52, 40},
    kInk{11, 10, 20}, kPaper{247, 245, 238}, kPaperDim{185, 180, 208}, kFaint{147, 141, 181},
    kLogText{205, 201, 222}, kViolet{59, 31, 179}, kAccent{104, 82, 232}, kAccentHover{124, 104, 240}, kRed{227, 38, 47},
    kRedLift{255, 72, 80}, kRedDrop{120, 16, 26}, kYellow{255, 225, 77}, kCyan{18, 214, 255},
    kMagenta{255, 46, 147}, kWhite{255, 255, 255};

// A colour faded with the current style alpha, so disabled custom widgets fade too.
ImU32 col(Rgb c, float alpha = 1) {
    const float a = std::clamp(alpha * ImGui::GetStyle().Alpha, 0.f, 1.f);
    return IM_COL32(c.r, c.g, c.b, static_cast<int>(a * 255));
}

ImVec4 vec(Rgb c, float alpha = 1) { return ImVec4(c.r / 255.f, c.g / 255.f, c.b / 255.f, alpha); }

ImVec2 add(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }

std::string format(const char* pattern, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, pattern);
    vsnprintf(buffer, sizeof(buffer), pattern, args);
    va_end(args);
    return buffer;
}

ImVec2 measure(ImFont* font, float size, const char* text, float wrap = 0) {
    return font->CalcTextSizeA(size, FLT_MAX, wrap, text);
}

void handCursor() {
    if (ImGui::IsItemHovered())
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
}

// Capitals, as the print sets everything but plain text (ASCII letters; the rest stays).
std::string upper(std::string_view text) {
    std::string out(text);
    for (char& c : out)
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
    return out;
}

// Text with `spacing` em between its letters, as the print sets labels (0.05) and kickers (0.14).
float spacedWidth(ImFont* font, float size, const char* text, float spacing) {
    float width = 0;
    for (const char* s = text; *s;) {
        unsigned int c = 0;
        const int n = ImTextCharFromUtf8(&c, s, nullptr);
        width += font->CalcTextSizeA(size, FLT_MAX, 0, s, s + n).x + (s[n] ? spacing * size : 0);
        s += n;
    }
    return width;
}

void spacedText(ImDrawList* draw, ImFont* font, float size, ImVec2 at, ImU32 color, const char* text, float spacing) {
    for (const char* s = text; *s;) {
        unsigned int c = 0;
        const int n = ImTextCharFromUtf8(&c, s, nullptr);
        draw->AddText(font, size, at, color, s, s + n);
        at.x += font->CalcTextSizeA(size, FLT_MAX, 0, s, s + n).x + spacing * size;
        s += n;
    }
}

// Lettering printed twice out of register under itself: a cyan ghost to the left, a magenta one to the right.
void misprint(ImDrawList* draw, ImFont* font, float size, ImVec2 at, ImU32 color, const char* text,
              float spacing = 0) {
    const float offset = std::max(1.f, std::round(size * 0.035f));
    const auto print = [&](ImVec2 p, ImU32 c) {
        if (spacing > 0)
            spacedText(draw, font, size, p, c, text, spacing);
        else
            draw->AddText(font, size, p, c, text);
    };
    print(ImVec2(at.x - offset, at.y), col(kCyan));
    print(ImVec2(at.x + offset, at.y), col(kMagenta));
    print(at, color);
}

// Turns what was drawn from vertex `start` on by `degrees` about `center`: nothing printed sits level.
void tilt(ImDrawList* draw, int start, ImVec2 center, float degrees) {
    const float a = degrees * 0.01745329f, c = std::cos(a), s = std::sin(a);
    for (int i = start; i < draw->VtxBuffer.Size; ++i) {
        ImVec2& p = draw->VtxBuffer[i].pos;
        const float x = p.x - center.x, y = p.y - center.y;
        p = ImVec2(center.x + x * c - y * s, center.y + x * s + y * c);
    }
}

// Ben-Day dots where another style would put a gradient: a staggered grid of `pitch`, each dot as large as
// `strength` (0 to 1) says at its centre, all of them inside the box.
template <class Strength>
void halftone(ImDrawList* draw, ImVec2 min, ImVec2 max, float pitch, ImU32 color, Strength strength) {
    const float largest = pitch * 0.34f;
    int row = 0;
    for (float y = min.y + pitch * 0.5f; y < max.y; y += pitch * 0.5f, ++row)
        for (float x = min.x + (row % 2 ? pitch : pitch * 0.5f); x < max.x; x += pitch) {
            const float radius = largest * std::clamp(strength(ImVec2(x, y)), 0.f, 1.f);
            if (radius >= 0.75f && x - radius >= min.x && x + radius <= max.x && y - radius >= min.y &&
                y + radius <= max.y)
                draw->AddCircleFilled(ImVec2(x, y), radius, color, radius < 2.5f ? 8 : 12);
        }
}

// A colour field that leans as the print's swipes do: its sides lean right toward the top.
void slanted(ImDrawList* draw, ImVec2 min, ImVec2 max, ImU32 color) {
    const float lean = (max.y - min.y) * kLean;
    draw->AddQuadFilled(ImVec2(min.x + lean, min.y), ImVec2(max.x + lean, min.y), max, ImVec2(min.x, max.y), color);
}

// A tooltip, wrapped.
void tip(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_PopupBg, vec(kSurfaceHover));
    ImGui::PushStyleColor(ImGuiCol_Border, vec(kFaint));
    ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaper));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x, ImGui::GetStyle().FramePadding.y));
    if (ImGui::BeginTooltip()) {
        ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0], 14);
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26);
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::PopFont();
        ImGui::EndTooltip();
    }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
}

// The steps the game's Settings offer too (SPIDY VR, vr_settings.hpp).
constexpr const char* kSnapTurns[] = {"Выкл.", "15\xC2\xB0", "30\xC2\xB0", "45\xC2\xB0", "60\xC2\xB0", "90\xC2\xB0"};
constexpr int kSnapValues[] = {0, 15, 30, 45, 60, 90};
constexpr const char* kSmoothTurns[] = {"Выкл.",          "60\xC2\xB0/s",  "90\xC2\xB0/s",
                                        "120\xC2\xB0/s", "180\xC2\xB0/s", "240\xC2\xB0/s"};
constexpr int kSmoothValues[] = {0, 60, 90, 120, 180, 240};
constexpr const char* kHaptics[] = {"Выкл.", "25%", "50%", "75%", "100%"};
constexpr int kHapticValues[] = {0, 25, 50, 75, 100};
// Upscaling: the percent of the eye's size, per side, the scene is rendered at (SessionOptions::upscale).
constexpr const char* kUpscales[] = {"Выкл. (100%)", "Высокое (77%)", "Качество (67%)", "Баланс (58%)",
                                     "Быстродействие (50%)"};
constexpr int kUpscaleValues[] = {100, 77, 67, 58, 50};
// The monitor in VR: how often the game window gets the left eye (SessionOptions::monitorRate).
constexpr const char* kMonitorRates[] = {"Каждый кадр", "60 в секунду", "30 в секунду", "15 в секунду", "5 в секунду"};
constexpr int kMonitorRateValues[] = {0, 60, 30, 15, 5};
constexpr const char* kScreenSizes[] = {"Малый", "Средний", "Большой"};
constexpr const char* kHudSizes[] = {"Выкл.", "Малый", "Средний", "Большой"};
constexpr const char* kScreenDepths[] = {"Выкл.", "Низкий", "Средний", "Высокий"};
// The button that shoots and holds webs (SessionOptions::triggerWebs: the second).
constexpr const char* kWebButtons[] = {"Грипс", "Курок"};
// How webs behave (SessionOptions::arcadeWebs: the second).
constexpr const char* kWebStyles[] = {"Реалистично", "Аркада"};
constexpr const char* kWeights[] = {"40%", "60%", "80%", "100%", "125%", "150%", "200%", "250%", "300%"};
constexpr int kWeightValues[] = {40, 60, 80, 100, 125, 150, 200, 250, 300};
constexpr const char* kFlipSpeeds[] = {"90\xC2\xB0/s",  "120\xC2\xB0/s", "150\xC2\xB0/s", "180\xC2\xB0/s",
                                       "240\xC2\xB0/s", "300\xC2\xB0/s", "360\xC2\xB0/s", "480\xC2\xB0/s"};
constexpr int kFlipSpeedValues[] = {90, 120, 150, 180, 240, 300, 360, 480};

// A choice of the SPIDY VR tab as the launcher writes its own: "ОЧЕНЬ МЕДЛЕННО", "20 СМ", "90°/С" as "Очень медленно",
// "20 см", "90°/с".
std::string launcherCase(std::string_view choice) {
    std::string text(choice);
    for (char& c : text)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    for (size_t i = 0; i + 1 < text.size(); ++i) {
        char& lead = text[i];
        char& letter = text[i + 1];
        if (lead == '\xD0' && letter >= '\x90' && letter <= '\x9F')
            letter = static_cast<char>(letter + 0x20);
        else if (lead == '\xD0' && letter >= '\xA0' && letter <= '\xAF') {
            lead = '\xD1';
            letter = static_cast<char>(letter - 0x20);
        } else if (lead == '\xD0' && letter == '\x81') {
            lead = '\xD1';
            letter = '\x91';
        } else
            continue;
        ++i;
    }
    const auto upper = [&](size_t i) {
        if (text[i] >= 'a' && text[i] <= 'z')
            text[i] = static_cast<char>(text[i] - 'a' + 'A');
        else if (i + 1 < text.size() && text[i] == '\xD0' && text[i + 1] >= '\xB0' && text[i + 1] <= '\xBF')
            text[i + 1] = static_cast<char>(text[i + 1] - 0x20);
        else if (i + 1 < text.size() && text[i] == '\xD1' && text[i + 1] >= '\x80' && text[i + 1] <= '\x8F') {
            text[i] = '\xD0';
            text[i + 1] = static_cast<char>(text[i + 1] + 0x20);
        } else if (i + 1 < text.size() && text[i] == '\xD1' && text[i + 1] == '\x91') {
            text[i] = '\xD0';
            text[i + 1] = '\x81';
        }
    };
    upper(0);
    return text;
}

} // namespace

void theme(ImGuiStyle& style) {
    style.WindowPadding = ImVec2(16, 16);
    style.FramePadding = ImVec2(10, 7);
    style.ItemSpacing = ImVec2(10, 10);
    style.ItemInnerSpacing = ImVec2(8, 6);
    // Printed boxes are square: only stickers (buttons, toggles, stamps) round their corners.
    style.WindowRounding = 0;
    style.ChildRounding = 0;
    style.FrameRounding = 0;
    style.PopupRounding = 0;
    style.GrabRounding = 0;
    style.ScrollbarRounding = 0;
    style.ScrollbarSize = 10;
    style.GrabMinSize = 12;
    style.WindowBorderSize = 0;
    style.ChildBorderSize = 1;
    style.PopupBorderSize = 1;
    style.FrameBorderSize = 1;
    style.DisabledAlpha = 0.45f;
    style.FontSizeBase = 15;
    style.SeparatorTextBorderSize = 1;
    auto* c = style.Colors;
    c[ImGuiCol_Text] = vec(kPaper);
    c[ImGuiCol_TextDisabled] = vec(kFaint);
    c[ImGuiCol_WindowBg] = vec(kGround);
    c[ImGuiCol_ChildBg] = vec(kSurface);
    c[ImGuiCol_PopupBg] = vec(kSurfaceHigh);
    c[ImGuiCol_Border] = vec(kLine);
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg] = vec(kSurfaceHigh);
    c[ImGuiCol_FrameBgHovered] = vec(kSurfaceHover);
    c[ImGuiCol_FrameBgActive] = vec(kSurfaceHover);
    c[ImGuiCol_Button] = vec(kSurfaceHigh);
    c[ImGuiCol_ButtonHovered] = vec(kSurfaceHover);
    c[ImGuiCol_ButtonActive] = vec(kViolet);
    c[ImGuiCol_Header] = vec(kViolet);
    c[ImGuiCol_HeaderHovered] = vec(kSurfaceHover);
    c[ImGuiCol_HeaderActive] = vec(kViolet);
    c[ImGuiCol_SliderGrab] = vec(kAccent);
    c[ImGuiCol_SliderGrabActive] = vec(kAccentHover);
    c[ImGuiCol_CheckMark] = vec(kAccent);
    c[ImGuiCol_ScrollbarBg] = vec(kGround, 0);
    c[ImGuiCol_ScrollbarGrab] = vec(kSurfaceHover);
    c[ImGuiCol_ScrollbarGrabHovered] = vec(kLine);
    c[ImGuiCol_ScrollbarGrabActive] = vec(kViolet);
    c[ImGuiCol_Separator] = vec(kLine);
    c[ImGuiCol_TextSelectedBg] = vec(kViolet, 0.85f);
    c[ImGuiCol_ModalWindowDimBg] = vec(kGround, 0.82f);
    c[ImGuiCol_NavCursor] = vec(kAccentHover);
}

App::App(HWND window, Fonts fonts, std::vector<Picture> controls, std::string updatedFrom)
    : window_(window), fonts_(fonts), controlsPictures_(std::move(controls)), settings_(loadSettings()),
      installFolder_(installFolder()), updatedFrom_(std::move(updatedFrom)) {
    scanner_.start(settings_);
    refreshProfiles();
    // A player's copy asks GitHub for a newer Spidy as it starts, unless the player turned that off.
    updater_.start(installFolder_, !installFolder_.empty() && settings_.updateCheck);
}

App::~App() {
    if (session_.running())
        session_.requestStop();
}

void App::rescan() {
    headset_.reset();
    scanner_.start(settings_);
}

void App::poll() {
    const Scan latest = scanner_.snapshot();
    // Remember the game's hash so the next start skips reading 120 MB.
    if (latest.done && !latest.hashValue.empty() && latest.hashValue != settings_.hashValue) {
        settings_.hashPath = latest.hashPath;
        settings_.hashSize = latest.hashSize;
        settings_.hashTime = latest.hashTime;
        settings_.hashValue = latest.hashValue;
        save();
    }
    const bool firstResult = latest.done && !scan_.done;
    scan_ = latest;
    if (firstResult || !runtime())
        chooseDefaultRuntime();
    const size_t before = log_.size();
    logCount_ = session_.lines(logCount_, log_);
    if (log_.size() != before)
        scrollLog_ = true;
    // What the VR settings were left at becomes the next session's options.
    for (size_t i = before; i < log_.size(); ++i)
        if (spidy::launcher::headsetSettings(log_[i].text, settings_.options))
            save();
    const Outcome install = vcInstall_.state();
    if (lastInstall_ == Outcome::running && install != Outcome::running)
        rescan();
    lastInstall_ = install;
    // A session that the game's administrator rights kept out: ask once, as it ends.
    const bool sessionRuns = session_.running();
    if (sessionRan_ && !sessionRuns && session_.exitCode() == spidy::launcher::kNeedsAdministratorExit)
        wantAdministrator_ = true;
    // A running game that already holds Spidy: ask once, as the session ends, whether to close it.
    if (sessionRan_ && !sessionRuns && session_.exitCode() == spidy::launcher::kCloseGameExit)
        wantCloseGame_ = true;
    // The SPIDY VR tab may have changed its own settings in spidy_vr.ini during the session.
    if (sessionRan_ && !sessionRuns)
        profilesStale_ = true;
    sessionRan_ = sessionRuns;
    update_ = updater_.status();
    // The new files are in place: this launcher closes, and main.cpp starts the new one.
    if (update_.state == UpdateState::installed)
        quit_ = true;
    if (closeAfterStop_ && !session_.running())
        quit_ = true;
}

bool App::busy() {
    return session_.running() || scanner_.busy() || headset_.state() == Outcome::running ||
           vcInstall_.state() == Outcome::running || updater_.busy();
}

bool App::allowClose() {
    if (!session_.running())
        return true;
    wantClose_ = true;
    return false;
}

const Runtime* App::runtime() {
    for (const auto& r : scan_.runtimes)
        if (_wcsicmp(r.manifest.c_str(), settings_.runtime.c_str()) == 0)
            return &r;
    return nullptr;
}

std::array<uint32_t, 2> App::eyeSize() {
    const auto eye = headset_.eye().value_or(std::array<uint32_t, 2>{3072, 3264});
    return spidy::scaledEyeSize(eye[0], eye[1], static_cast<uint32_t>(settings_.options.renderScale));
}

std::string App::summary() {
    namespace text = spidy::launcher;
    text::SupportFacts facts;
    facts.version = kVersion;
    // The session this launcher ran last; before it has run one, the last one in the reports folder.
    std::string session;
    for (const auto& line : log_)
        session += line.text + "\n";
    if (session.empty() && !scan_.root.empty())
        session = lastConsoleLog(scan_.root);
    facts.session = text::sessionEnd(session);
    if (scan_.done) {
        const Runtime* chosen = runtime();
        facts.runtime = scan_.runtimes.empty() ? "не установлен" : chosen ? chosen->name : "Автоматически";
        for (const auto& r : scan_.runtimes)
            facts.runtime += (&r == &scan_.runtimes.front() ? "; установлено: " : ", ") + r.name +
                             (r.active ? " (активна в Windows)" : "");
        // The game's row, without its path.
        const std::string version = scan_.gameVersion.empty() ? "" : " " + scan_.gameVersion;
        if (scan_.gameExe.empty())
            facts.game = scan_.epicFound ? "только версия Epic Games Store, с которой Spidy не работает"
                                         : "не найдена";
        else if (scan_.build == Build::supported)
            facts.game = scan_.gameSource + ", поддерживаемая версия" + version;
        else if (scan_.build == Build::sameVersion)
            facts.game = scan_.gameSource + ", версия" + version + ", но не файл Steam";
        else if (scan_.build == Build::unsupported)
            facts.game = scan_.gameSource + ", не поддерживается. " +
                         text::unsupportedGame(scan_.gameVersion, scan_.expectedVersion, scan_.steamApp);
        else if (scan_.build == Build::unreadable)
            facts.game = scan_.gameSource + ", не удалось прочитать Spider-Man.exe";
    }
    // The headset as the check found it; unchecked, as the session found it.
    if (headset_.state() != Outcome::idle)
        facts.headset = headset_.summary();
    else if (session.find("Шлем доступен: ") != std::string::npos)
        facts.headset = text::headsetSummary(session, true) + " (в прошлой сессии)";
    else
        facts.headset = "не проверено";
    facts.pc = hardware();
    const auto& o = settings_.options;
    // A value the list of steps does not have counts as the nearest one.
    size_t upscale = 0;
    for (size_t i = 1; i < std::size(kUpscaleValues); ++i)
        if (std::abs(kUpscaleValues[i] - o.upscale) < std::abs(kUpscaleValues[upscale] - o.upscale))
            upscale = i;
    facts.upscaling = kUpscales[upscale];
    facts.renderResolution = format("%d%%", o.renderScale);
    facts.webButton = kWebButtons[o.triggerWebs ? 1 : 0];
    return text::supportSummary(facts);
}

// A chosen runtime that is no longer installed gives way to Automatic.
void App::chooseDefaultRuntime() {
    if (runtime() || settings_.runtime == kAutoRuntime || scan_.runtimes.empty())
        return;
    settings_.runtime = kAutoRuntime;
}

std::vector<std::string> App::blockers() {
    std::vector<std::string> reasons;
    if (!scan_.done)
        return {"Проверка этого ПК..."};
    if (scan_.root.empty() || !scan_.missing.empty() || scan_.python.empty())
        reasons.push_back("Файлы Spidy неполные.");
    else if (!scan_.writable)
        reasons.push_back("Spidy не может писать в своей папке.");
    if (scan_.gameExe.empty())
        reasons.push_back("Игра не найдена.");
    else if (scan_.build == Build::checking)
        reasons.push_back("Проверка версии игры...");
    else if (scan_.build != Build::supported && scan_.build != Build::sameVersion)
        reasons.push_back("Эта версия игры не поддерживается.");
    if (scan_.runtimes.empty())
        reasons.push_back("Среда выполнения VR не установлена.");
    if (!scan_.vcCurrent)
        reasons.push_back("Нужна среда Visual C++.");
    return reasons;
}

void App::start(bool closeGame) {
    startError_.clear();
    administratorError_.clear();
    const auto report = newReportPath(scan_.root);
    const auto* chosen = runtime();
    const auto args = spidy::launcher::sessionArguments(settings_.options, report, chosen ? chosen->manifest : L"",
                                                        newStopEventName(), closeGame, scan_.gameExe);
    log_.clear();
    logCount_ = 0;
    if (!session_.start(scan_.python, scan_.root, args, report, startError_))
        return;
    save();
}

// Windows asks the player first; this launcher closes once the new one has started.
void App::restartElevated() {
    if (restartAsAdministrator(administratorError_))
        quit_ = true;
}

void App::copyLog() {
    std::string all;
    for (const auto& line : log_)
        all += line.text + "\n";
    ImGui::SetClipboardText(all.empty() ? startError_.c_str() : all.c_str());
}

// --- Widgets -----------------------------------------------------------------

bool App::beginCard(const char* id, ImVec2 size, int childFlags) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, vec(kSurface));
    ImGui::PushStyleColor(ImGuiCol_Border, vec(kLine));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(20), S(16)));
    // Content-sized cards scroll with their parent, including while the mouse is over a control.
    const int windowFlags = ImGuiWindowFlags_NoScrollbar |
                            ((childFlags & ImGuiChildFlags_AutoResizeY) ? ImGuiWindowFlags_NoScrollWithMouse : 0);
    const bool open = ImGui::BeginChild(id, size, ImGuiChildFlags_Borders | childFlags, windowFlags);
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
    if (open) {
        // Dots rising into its top right corner.
        auto* draw = ImGui::GetWindowDrawList();
        const ImVec2 min = ImGui::GetWindowPos(), max = add(min, ImGui::GetWindowSize());
        const float reach = S(170);
        draw->PushClipRect(min, max);
        halftone(draw, ImVec2(max.x - reach, min.y + S(1)), ImVec2(max.x - S(1), min.y + reach), S(8), col(kDots),
                 [&](ImVec2 p) { return 0.85f - std::hypot(max.x - p.x, p.y - min.y) / reach; });
        draw->PopClipRect();
    }
    firstOption_ = true;
    return open;
}

void App::endCard() { ImGui::EndChild(); }

// A card's name as the print's kicker: small spaced capitals after a red slash.
void App::cardTitle(const char* title, float rightWidth) {
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float height = ImGui::GetFrameHeight(), size = S(14);
    const float y = at.y + (height - size) * 0.5f;
    slanted(draw, ImVec2(at.x, y + size * 0.18f), ImVec2(at.x + S(4), y + size * 0.86f), col(kRed));
    spacedText(draw, fonts_.kicker, size, ImVec2(at.x + S(14), y), col(kPaperDim), upper(title).c_str(), 0.14f);
    // The caller may put buttons on the right of the title line.
    ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x - rightWidth, height));
    if (rightWidth > 0)
        ImGui::SameLine(0, 0);
}

// A dark disc with the mark in its colour; only a fault fills it, to be seen first.
void App::statusMark(ImDrawList* draw, ImVec2 c, Mark mark) {
    const float r = S(11), w = S(2.2f);
    switch (mark) {
    case Mark::ok:
        draw->AddCircleFilled(c, r, col(kSurfaceHover), 24);
        draw->PathLineTo(ImVec2(c.x - r * 0.42f, c.y + r * 0.02f));
        draw->PathLineTo(ImVec2(c.x - r * 0.1f, c.y + r * 0.34f));
        draw->PathLineTo(ImVec2(c.x + r * 0.46f, c.y - r * 0.32f));
        draw->PathStroke(col(kCyan), 0, w);
        break;
    case Mark::error:
        draw->AddCircleFilled(c, r, col(kRed), 24);
        draw->AddLine(ImVec2(c.x - r * 0.36f, c.y - r * 0.36f), ImVec2(c.x + r * 0.36f, c.y + r * 0.36f), col(kWhite), w);
        draw->AddLine(ImVec2(c.x + r * 0.36f, c.y - r * 0.36f), ImVec2(c.x - r * 0.36f, c.y + r * 0.36f), col(kWhite), w);
        break;
    case Mark::warning:
        draw->AddCircleFilled(c, r, col(kSurfaceHover), 24);
        draw->AddLine(ImVec2(c.x, c.y - r * 0.5f), ImVec2(c.x, c.y + r * 0.12f), col(kYellow), w);
        draw->AddCircleFilled(ImVec2(c.x, c.y + r * 0.44f), S(1.5f), col(kYellow));
        break;
    case Mark::info:
        draw->AddCircleFilled(c, r, col(kSurfaceHover), 24);
        draw->AddCircleFilled(ImVec2(c.x, c.y - r * 0.42f), S(1.5f), col(kPaper));
        draw->AddLine(ImVec2(c.x, c.y - r * 0.08f), ImVec2(c.x, c.y + r * 0.48f), col(kPaper), w);
        break;
    case Mark::busy: {
        // Held poses, twelve a second, as the print moves: the arc steps round.
        const float a = std::floor(static_cast<float>(ImGui::GetTime()) * 12) * 0.5235988f;
        draw->AddCircle(c, r * 0.72f, col(kLine), 24, w);
        draw->PathArcTo(c, r * 0.72f, a, a + 2.1f, 16);
        draw->PathStroke(col(kCyan), 0, w);
        break;
    }
    }
}

bool App::button(const char* label, float width, Ink ink, const char* icon) {
    const ImVec2 size(width, ImGui::GetFrameHeight());
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(label, size);
    handCursor();
    const bool hovered = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
    const bool primary = ink == Ink::primary, support = ink == Ink::support;
    auto* draw = ImGui::GetWindowDrawList();
    // It dips while pressed.
    const ImVec2 sink = held ? ImVec2(0, S(1)) : ImVec2(0, 0);
    const ImVec2 min = add(at, sink), max = add(add(at, size), sink);
    const float rounding = S(4);
    draw->AddRectFilled(min, max, primary ? col(hovered ? kRedLift : kRed) : col(hovered ? kSurfaceHover : kSurfaceHigh),
                        rounding);
    if (!primary)
        draw->AddRect(min, max, support ? col(kYellow) : col(hovered ? kFaint : kLine), rounding, 0,
                      S(support ? 1.5f : 1));
    const char* end = std::strstr(label, "##");
    const std::string text = upper(end ? std::string_view(label, end - label) : std::string_view(label));
    const float fontSize = S(15), spacing = 0.05f;
    const float textWidth = spacedWidth(fonts_.label, fontSize, text.c_str(), spacing);
    const float iconWidth = icon && fonts_.icons ? measure(fonts_.label, fontSize, icon).x + S(8) : 0;
    float x = min.x + std::max(S(8), (size.x - textWidth - iconWidth) * 0.5f);
    const float y = min.y + (size.y - fontSize) * 0.5f;
    const ImU32 color = col(primary ? kWhite : support ? kYellow : kPaper);
    if (iconWidth > 0) {
        draw->AddText(fonts_.label, fontSize, ImVec2(x, y - S(1)), color, icon);
        x += iconWidth;
    }
    spacedText(draw, fonts_.label, fontSize, ImVec2(x, y), color, text.c_str(), spacing);
    return clicked;
}

bool App::sticker(const char* id, const char* icon, const char* label, const char* line, ImVec2 size,
                  const Paint& paint, bool enabled) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float drop = paint.drop ? std::round(std::max(S(4), size.y * 0.07f)) : 0;
    ImGui::BeginDisabled(!enabled);
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(size.x + drop, size.y + drop));
    ImGui::EndDisabled();
    if (enabled)
        handCursor();
    const bool hovered = enabled && ImGui::IsItemHovered(), held = enabled && ImGui::IsItemActive();
    auto* draw = ImGui::GetWindowDrawList();
    // Pressed, it sinks onto its drop, or dips.
    const float shift = held ? std::max(drop - S(1), S(1)) : 0;
    const ImVec2 min(at.x + shift, at.y + shift), max(at.x + size.x + shift, at.y + size.y + shift);
    const float rounding = S(6);
    if (drop > 0)
        draw->AddRectFilled(ImVec2(at.x + drop, at.y + drop), ImVec2(at.x + size.x + drop, at.y + size.y + drop),
                            enabled ? paint.drop : col(kLine), rounding);
    draw->AddRectFilled(min, max, !enabled ? col(kSurfaceHigh) : hovered ? paint.hover : paint.fill, rounding);
    draw->AddRect(min, max, enabled ? paint.keyline : col(kLine), rounding, 0, S(1.5f));
    const ImU32 text = enabled ? paint.lettering : col(kFaint);
    const std::string words = upper(label);
    const float labelSize = line ? size.y * 0.46f : size.y * 0.5f, lineSize = size.y * 0.24f;
    const float iconSize = labelSize * 0.62f;
    const float iconWidth = icon && fonts_.icons ? measure(fonts_.label, iconSize, icon).x + labelSize * 0.32f : 0;
    const float wordsWidth = measure(fonts_.display, labelSize, words.c_str()).x;
    // The display face's capitals stand in the middle of its line, a little low: lift them.
    const float blockHeight = labelSize * 0.78f + (line ? lineSize * 0.85f : 0);
    const float y = min.y + (size.y - blockHeight) * 0.5f - labelSize * 0.16f;
    float x = min.x + (size.x - wordsWidth - iconWidth) * 0.5f;
    if (iconWidth > 0) {
        draw->AddText(fonts_.label, iconSize, ImVec2(x, y + (labelSize - iconSize) * 0.5f), text, icon);
        x += iconWidth;
    }
    draw->AddText(fonts_.display, labelSize, ImVec2(x, y), text, words.c_str());
    if (line) {
        const std::string small = upper(line);
        const float lineWidth = spacedWidth(fonts_.kicker, lineSize, small.c_str(), 0.12f);
        spacedText(draw, fonts_.kicker, lineSize, ImVec2(min.x + (size.x - lineWidth) * 0.5f, y + labelSize * 0.84f),
                   text, small.c_str(), 0.12f);
    }
    return clicked;
}

bool App::toggle(const char* id, bool* value) {
    const float h = S(22), w = S(42);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(w, h));
    if (clicked)
        *value = !*value;
    handCursor();
    const bool hovered = ImGui::IsItemHovered();
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 end(at.x + w, at.y + h);
    draw->AddRectFilled(at, end,
                        *value ? col(hovered ? kAccentHover : kAccent) : col(hovered ? kSurfaceHover : kSurfaceHigh),
                        h * 0.5f);
    if (!*value)
        draw->AddRect(at, end, col(hovered ? kFaint : kLine), h * 0.5f, 0, S(1));
    const float knob = *value ? end.x - h * 0.5f : at.x + h * 0.5f;
    draw->AddCircleFilled(ImVec2(knob, at.y + h * 0.5f), h * 0.5f - S(4), *value ? col(kPaper) : col(kPaperDim), 20);
    return clicked;
}

bool App::slider(const char* id, int* value, int lowest, int highest, const char* format) {
    // ImGui's own slider takes the mouse and the keyboard, unseen.
    const ImVec4 clear(0, 0, 0, 0);
    for (const ImGuiCol part : {ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive, ImGuiCol_Border,
                                ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive, ImGuiCol_Text})
        ImGui::PushStyleColor(part, clear);
    const bool changed = ImGui::SliderInt(id, value, lowest, highest, format, ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopStyleColor(7);
    handCursor();
    const bool hovered = ImGui::IsItemHovered(), active = ImGui::IsItemActive();
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
    const float share = std::clamp(static_cast<float>(*value - lowest) / static_cast<float>(highest - lowest), 0.f, 1.f);
    const float fill = min.x + std::max(S(6), (max.x - min.x) * share);
    draw->AddRectFilled(min, max, col(hovered || active ? kSurfaceHover : kSurfaceHigh));
    draw->AddRectFilled(min, ImVec2(fill, max.y), col(hovered || active ? kAccentHover : kAccent));
    draw->AddRect(min, max, col(hovered || active ? kFaint : kLine), 0, 0, S(1));
    char text[32];
    std::snprintf(text, sizeof(text), format, *value);
    const float size = ImGui::GetFontSize();
    const ImVec2 extent = measure(ImGui::GetFont(), size, text);
    draw->AddText(ImGui::GetFont(), size,
                  ImVec2(min.x + (max.x - min.x - extent.x) * 0.5f, min.y + (max.y - min.y - extent.y) * 0.5f),
                  col(kPaper), text);
    return changed;
}

bool App::link(const char* label) {
    ImGui::PushStyleColor(ImGuiCol_Text, vec(kCyan));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    const bool clicked = ImGui::IsItemClicked();
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, max.y), max, col(kCyan), 1);
    }
    return clicked;
}

float App::captionBox(ImDrawList* draw, ImVec2 at, float width, const std::string& text, Caption paper,
                      const std::string& emphasis) {
    // The narrator's capitals beside a bar in the caption's colour: the print's caption box without its paper.
    const Rgb bar = paper == Caption::alert ? kRed : paper == Caption::fact ? kPaperDim : kYellow;
    const ImU32 accent = col(paper == Caption::alert ? kRedLift : kYellow);
    const float size = S(16.5f), indent = S(18);
    const float wrap = width - indent;
    const std::string words = upper(text), loud = upper(emphasis);
    const float wordsHeight = words.empty() ? 0 : measure(fonts_.narration, size, words.c_str(), wrap).y;
    const float loudHeight = loud.empty() ? 0 : measure(fonts_.narration, size, loud.c_str(), wrap).y;
    const float height = wordsHeight + loudHeight + S(4);
    if (!draw)
        return height;
    draw->AddRectFilled(ImVec2(at.x, at.y + S(1)), ImVec2(at.x + S(4), at.y + height - S(1)), col(bar));
    draw->AddText(fonts_.narration, size, ImVec2(at.x + indent, at.y + S(2)), col(kPaper), words.c_str(), nullptr, wrap);
    if (!loud.empty())
        draw->AddText(fonts_.narration, size, ImVec2(at.x + indent, at.y + S(2) + wordsHeight), accent, loud.c_str(),
                      nullptr, wrap);
    return height;
}

float App::stamp(ImDrawList* draw, ImVec2 at, const char* text, ImU32 fill, ImU32 lettering, ImU32 keyline,
                 float size, float degrees, ImU32 dot) {
    const std::string words = upper(text);
    const float spacing = 0.06f, dotWidth = dot ? size * 0.72f : 0;
    const ImVec2 pad(size * 0.6f, size * 0.24f);
    const float width = spacedWidth(fonts_.label, size, words.c_str(), spacing) + dotWidth + pad.x * 2;
    const ImVec2 min(at.x, at.y - size * 0.5f - pad.y), max(at.x + width, at.y + size * 0.5f + pad.y);
    const float rounding = S(4);
    const int start = draw->VtxBuffer.Size;
    draw->AddRectFilled(min, max, fill, rounding);
    draw->AddRect(min, max, keyline, rounding, 0, S(1.5f));
    // On the beat of Spidy's videos (120 a minute): on for a beat, off for the next.
    if (dot && std::fmod(ImGui::GetTime(), 1.0) < 0.5)
        draw->AddCircleFilled(ImVec2(min.x + pad.x + size * 0.2f, at.y), size * 0.2f, dot, 12);
    spacedText(draw, fonts_.label, size, ImVec2(min.x + pad.x + dotWidth, at.y - size * 0.54f), lettering,
               words.c_str(), spacing);
    tilt(draw, start, ImVec2((min.x + max.x) * 0.5f, at.y), degrees);
    return width;
}

float App::wordmark(ImDrawList* draw, ImVec2 at, float size) {
    misprint(draw, fonts_.label, size, at, col(kPaper), "SPIDY", 0.1f);
    return spacedWidth(fonts_.label, size, "SPIDY", 0.1f);
}

// Spidy's mark: a red disc with a white web (the window icon is the same picture).
void App::badge(ImDrawList* draw, ImVec2 c, float r) {
    draw->AddCircleFilled(c, r, col(kRed), 48);
    const ImU32 line = col(kWhite);
    const float thickness = std::max(1.f, r * 0.055f);
    constexpr int spokes = 8;
    for (int i = 0; i < spokes; ++i) {
        const float a = i * 6.2831853f / spokes + 0.39f;
        draw->AddLine(c, ImVec2(c.x + std::cos(a) * r * 0.8f, c.y + std::sin(a) * r * 0.8f), line, thickness);
    }
    for (float ring : {0.3f, 0.52f, 0.74f})
        for (int i = 0; i < spokes; ++i) {
            const float a0 = i * 6.2831853f / spokes + 0.39f, a1 = (i + 1) * 6.2831853f / spokes + 0.39f;
            const ImVec2 p0(c.x + std::cos(a0) * r * ring, c.y + std::sin(a0) * r * ring);
            const ImVec2 p1(c.x + std::cos(a1) * r * ring, c.y + std::sin(a1) * r * ring);
            // Each thread sags a little toward the centre, as a real web does.
            const float mid = (a0 + a1) * 0.5f, sag = ring * 0.86f;
            draw->AddBezierQuadratic(p0, ImVec2(c.x + std::cos(mid) * r * sag, c.y + std::sin(mid) * r * sag), p1, line,
                                     thickness, 8);
        }
}

// --- Layout ----------------------------------------------------------------------

void App::frame(float scale) {
    scale_ = scale;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##spidy", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    header();
    tabs();
    const float top = kHeaderHeight + kTabsHeight + 18;
    const ImVec2 origin(viewport->Pos.x + S(22), viewport->Pos.y + S(top));
    const ImVec2 size(viewport->Size.x - S(44), viewport->Size.y - S(top + 22));
    if (size.x > 0 && size.y > 0) {
        switch (tab_) {
        case Tab::play: play(origin, size); break;
        case Tab::options: options(origin, size); break;
        case Tab::controls: controls(origin, size); break;
        case Tab::about: about(origin, size); break;
        }
    }
    modals();
    ImGui::End();
}

void App::header() {
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetWindowPos();
    const float width = ImGui::GetWindowWidth(), height = S(kHeaderHeight);
    // Faint dots rising into the top right corner, as on the cards.
    const ImVec2 corner(at.x + width, at.y);
    const float reach = S(300);
    halftone(draw, ImVec2(corner.x - reach * 1.8f, at.y), ImVec2(corner.x, at.y + height), S(9), col(kDotsStrong),
             [&](ImVec2 p) { return 0.9f - std::hypot((corner.x - p.x) / 1.8f, p.y - corner.y) / reach; });
    // Spidy's disc and its name in the misprint.
    const ImVec2 center(at.x + S(24 + 27), at.y + height * 0.5f);
    badge(draw, center, S(27));
    const float x = center.x + S(27 + 18);
    const float nameSize = S(46);
    const float nameWidth = wordmark(draw, ImVec2(x, at.y + S(9)), nameSize);
    // The release as an issue, and its price (the corner box of Spidy's videos).
    {
        const std::string number = format("NO. %s", kVersion);
        const float size = S(15.5f), spacing = 0.05f;
        const ImVec2 pad(S(9), S(4));
        const float numberWidth = spacedWidth(fonts_.label, size, number.c_str(), spacing) + pad.x * 2;
        const float freeWidth = spacedWidth(fonts_.label, size, "FREE", spacing) + pad.x * 2;
        const ImVec2 min(x + nameWidth + S(18), at.y + S(25));
        const ImVec2 max(min.x + numberWidth + freeWidth, min.y + size + pad.y * 2);
        const int start = draw->VtxBuffer.Size;
        draw->AddRectFilled(min, ImVec2(min.x + numberWidth, max.y), col(kPaper));
        draw->AddRectFilled(ImVec2(min.x + numberWidth, min.y), max, col(kYellow));
        draw->AddLine(ImVec2(min.x + numberWidth, min.y), ImVec2(min.x + numberWidth, max.y), col(kInk), S(1.5f));
        draw->AddRect(min, max, col(kInk), 0, 0, S(2));
        spacedText(draw, fonts_.label, size, ImVec2(min.x + pad.x, min.y + pad.y - S(1)), col(kInk), number.c_str(),
                   spacing);
        spacedText(draw, fonts_.label, size, ImVec2(min.x + numberWidth + pad.x, min.y + pad.y - S(1)), col(kInk),
                   "FREE", spacing);
        tilt(draw, start, ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f), -2);
    }
    const float kicker = S(13);
    const char* what = "VR-МОД ДЛЯ MARVEL'S SPIDER-MAN REMASTERED";
    const ImVec2 line(x + S(2), at.y + S(61));
    spacedText(draw, fonts_.kicker, kicker, line, col(kPaperDim), what, 0.1f);
    const std::string by = "  \xC2\xB7  BY " + upper(kAuthor);
    spacedText(draw, fonts_.kicker, kicker, ImVec2(line.x + spacedWidth(fonts_.kicker, kicker, what, 0.1f), line.y),
               col(kPaper), by.c_str(), 0.1f);

    // Where players meet, quietly, and the tip jar in yellow: the README's buttons, as wide as their words.
    const float buttonHeight = S(50);
    const auto stickerWidth = [&](const char* label, const char* icon) {
        const float labelSize = buttonHeight * 0.46f, iconSize = labelSize * 0.62f;
        const float iconWidth = icon && fonts_.icons ? measure(fonts_.label, iconSize, icon).x + labelSize * 0.32f : 0;
        return std::max(S(178), measure(fonts_.display, labelSize, upper(label).c_str()).x + iconWidth + S(36));
    };
    const float kofiWidth = stickerWidth("Купите мне кофе", kHeart);
    float buttonX = at.x + width - S(26) - kofiWidth;
    const float buttonY = at.y + (height - buttonHeight) * 0.5f;
    ImGui::SetCursorScreenPos(ImVec2(buttonX, buttonY));
    if (sticker("##kofi", kHeart, "Купите мне кофе", "on Ko-fi", ImVec2(kofiWidth, buttonHeight),
                {col(kSurfaceHigh), col(kSurfaceHover), col(kYellow), col(kYellow), 0}))
        openUrl(kKofiUrl);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        tip("Spidy бесплатен; AI-токены, на которых он сделан, — нет. Кофе на Ko-fi оплачивает обновления и следующую полную VR-конвертацию.");
    const float discordWidth = stickerWidth("Заходите в Discord", nullptr);
    buttonX -= discordWidth + S(14);
    ImGui::SetCursorScreenPos(ImVec2(buttonX, buttonY));
    if (sticker("##discord", nullptr, "Заходите в Discord", "Новости · помощь · клипы",
                ImVec2(discordWidth, buttonHeight), {col(kSurfaceHigh), col(kSurfaceHover), col(kPaper), col(kLine), 0}))
        openUrl(kDiscordUrl);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        tip("Где обитают игроки: новости о релизах, помощь при сбоях и клипы.");
}

void App::tabs() {
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 window = ImGui::GetWindowPos();
    const float width = ImGui::GetWindowWidth(), y = window.y + S(kHeaderHeight), height = S(kTabsHeight);
    draw->AddLine(ImVec2(window.x, y + height - 1), ImVec2(window.x + width, y + height - 1), col(kLine), 1);
    float x = window.x + S(12);
    const std::pair<Tab, const char*> items[] = {
        {Tab::play, "Играть"}, {Tab::options, "Настройки"}, {Tab::controls, "Управление"}, {Tab::about, "О программе"}};
    const float size = S(19), spacing = 0.06f;
    for (const auto& [tab, label] : items) {
        const std::string text = upper(label);
        const float itemWidth = spacedWidth(fonts_.label, size, text.c_str(), spacing) + S(40);
        ImGui::SetCursorScreenPos(ImVec2(x, y));
        if (ImGui::InvisibleButton(label, ImVec2(itemWidth, height)))
            tab_ = tab;
        handCursor();
        const bool active = tab_ == tab, hovered = ImGui::IsItemHovered();
        // The tab you are on is underlined with a red swipe.
        if (active)
            slanted(draw, ImVec2(x + S(16), y + height - S(10)), ImVec2(x + itemWidth - S(20), y + height - S(6)),
                    col(kRed));
        spacedText(draw, fonts_.label, size, ImVec2(x + S(18), y + (height - size) * 0.5f - S(3)),
                   col(active || hovered ? kPaper : kPaperDim), text.c_str(), spacing);
        x += itemWidth;
    }
    // Right: VR running, as a stamp whose dot blinks on the beat.
    if (session_.running()) {
        const bool stopping = session_.stopRequested();
        const char* label = stopping ? "Остановка VR" : "VR работает";
        const float stampSize = S(15);
        const float stampWidth =
            spacedWidth(fonts_.label, stampSize, upper(label).c_str(), 0.06f) + stampSize * (0.72f + 1.2f);
        const ImU32 tint = col(stopping ? kYellow : kRedLift);
        stamp(draw, ImVec2(window.x + width - S(28) - stampWidth, y + height * 0.5f - S(1)), label, col(kSurface),
              tint, tint, stampSize, 0, tint);
    }
}

void App::play(ImVec2 origin, ImVec2 size) {
    float top = origin.y;
    ImGui::SetCursorScreenPos(origin);
    if (const float height = updateBanner(size.x); height > 0) {
        top += height + S(18);
    } else if (!settings_.shortcutsAsked && scan_.done) {
        ImGui::SetCursorScreenPos(origin);
        shortcutBanner(size.x);
        top += S(58) + S(18);
    }
    const float gap = S(20);
    const float panelWidth = std::clamp(size.x * 0.4f, S(380), S(470));
    const float rightWidth = size.x - panelWidth - gap;
    const float bottom = origin.y + size.y;
    // Left: VR itself.
    ImGui::SetCursorScreenPos(ImVec2(origin.x, top));
    startPanel(ImVec2(panelWidth, bottom - top));
    // Right: this PC, then the session's messages.
    const float rightX = origin.x + panelWidth + gap;
    ImGui::SetCursorScreenPos(ImVec2(rightX, top));
    ImGui::BeginGroup();
    setupCard(rightWidth);
    ImGui::EndGroup();
    const float logTop = ImGui::GetItemRectMax().y + S(16);
    if (bottom - logTop > S(90)) {
        ImGui::SetCursorScreenPos(ImVec2(rightX, logTop));
        logCard(ImVec2(rightWidth, bottom - logTop));
    }
}

void App::startPanel(ImVec2 size) {
    const bool running = session_.running();
    const auto reasons = blockers();
    const auto seen = [&](const char* text) {
        return std::any_of(log_.begin(), log_.end(),
                           [&](const LogLine& l) { return l.text.find(text) != std::string::npos; });
    };
    // How far the session got, on show after it ended too: 1 the headset, 2 the game, 3 in VR.
    const int reached = seen("Рендеринг ") || seen("Память рендера:") ? 3
                        : seen("Запуск Spider-Man") || seen("Использую запущенную игру") || seen("Закрытие Spider-Man")
                            ? 2
                            : 1;
    enum class Step { pending, active, done, failed };
    Step steps[3] = {Step::pending, Step::pending, Step::pending};
    const auto progress = [&](Step state) {
        for (int i = 0; i < 3; ++i)
            steps[i] = i + 1 < reached ? Step::done : i + 1 == reached ? state : Step::pending;
    };
    // What is happening: a headline, the narrator's line (and a second, yellow one), and the details.
    std::string headline, narration, aside, detail;
    Rgb tint = kPaper;
    Caption paper = Caption::narrator;
    bool offerAdministrator = false, offerCloseGame = false, offerHelp = false, offerCoffee = false;
    if (running) {
        progress(Step::active);
        const auto elapsed = static_cast<int>(
            std::chrono::duration<double>(std::chrono::steady_clock::now() - session_.started()).count());
        if (session_.stopRequested()) {
            headline = "Остановка VR";
            narration = "Spidy возвращает игру. И сохраняет отчёт о сессии.";
            tint = kYellow;
        } else if (reached == 3) {
            headline = format("In VR  \xC2\xB7  %d:%02d", elapsed / 60, elapsed % 60);
            narration = "Держите окно игры впереди. За другими окнами игра встаёт на паузу.";
            tint = kCyan;
        } else if (seen("Запуск Spider-Man") || seen("Использую запущенную игру")) {
            headline = seen("Использую запущенную игру") ? "Подключение к игре" : "Запуск игры";
            narration = "Меню показываются на экране в шлеме. Выберите сохранение контроллерами.";
        } else if (seen("Закрытие Spider-Man")) {
            headline = "Закрытие игры";
            narration = "Игра сохраняется при выходе. Затем Spidy запускает её снова.";
        } else {
            headline = "Запуск VR";
            narration = "Наденьте шлем. Держите его подключённым.";
        }
    } else if (auto code = session_.exitCode()) {
        std::string error;
        for (auto it = log_.rbegin(); it != log_.rend() && error.empty(); ++it)
            if (it->kind == LineKind::error)
                error = it->text;
        if (error.rfind("Spidy VR недоступен: ", 0) == 0)
            error = error.substr(22);
        if (*code == 0) {
            progress(Step::done);
            headline = "Сессия завершена";
            narration = "Её отчёт в папке reports.";
            // After a session that got into VR, the tip jar.
            if (reached == 3) {
                aside = "Понравилось? Купите мне кофе: это оплатит следующее обновление.";
                offerCoffee = true;
            }
        } else if (*code == 130) {
            progress(Step::pending);
            headline = "Запуск VR отменён";
            narration = "Нажмите ЗАПУСТИТЬ VR, когда будете готовы.";
            tint = kPaperDim;
        } else if (*code == spidy::launcher::kNeedsAdministratorExit) {
            progress(Step::failed);
            headline = "Нужны права администратора";
            narration = "Steam или игра запущены от администратора. Значит, и Spidy тоже.";
            paper = Caption::alert;
            detail = administratorError_;
            offerAdministrator = true;
        } else if (*code == spidy::launcher::kCloseGameExit) {
            progress(Step::failed);
            headline = "Сначала закройте игру";
            narration = "Spidy может закрыть игру за вас, затем запустить её и VR снова.";
            detail = error;
            offerCloseGame = true;
        } else {
            progress(Step::failed);
            headline = *code == 2 ? "VR не удалось запустить" : format("VR остановлен (код %lu)", *code);
            narration = "Причина в журнале. Скопируйте его и спросите в Discord.";
            paper = Caption::alert;
            detail = error;
            offerHelp = true;
        }
    } else if (!startError_.empty()) {
        headline = "VR не удалось запустить";
        narration = "Скопируйте, что пошло не так, и спросите в Discord.";
        paper = Caption::alert;
        detail = startError_;
        offerHelp = true;
    } else if (!reasons.empty()) {
        // Checks still running are no fault: they only make VR wait.
        const bool waiting = std::all_of(reasons.begin(), reasons.end(),
                                         [](const std::string& r) { return r.rfind("Проверка", 0) == 0; });
        headline = waiting ? "Проверка этого ПК" : "Пока не готово";
        narration = waiting ? "Spidy ищет игру, среду VR и свои файлы."
                            : "Исправьте красное на вкладке «Этот ПК», затем ЗАПУСТИТЬ VR.";
        if (!waiting)
            for (const auto& r : reasons)
                detail += (detail.empty() ? "" : " ") + r;
        tint = waiting ? kPaper : kYellow;
    } else {
        headline = "Готово";
        narration = "Подключите шлем. Затем нажмите ЗАПУСТИТЬ VR.";
    }

    // A card as the others are, a little lighter.
    ImGui::PushStyleColor(ImGuiCol_ChildBg, vec(kSurface));
    ImGui::PushStyleColor(ImGuiCol_Border, vec(kLine));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(22), S(20)));
    const bool open = ImGui::BeginChild("##start", size, ImGuiChildFlags_Borders,
                                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
    if (!open) {
        ImGui::EndChild();
        return;
    }
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 min = ImGui::GetWindowPos(), max = add(min, ImGui::GetWindowSize());
    const float padX = S(22), padY = S(20);
    // Words and buttons in front; the dots go behind them once the steps' place is known.
    draw->ChannelsSplit(2);
    draw->ChannelsSetCurrent(1);
    const float left = min.x + padX, innerWidth = max.x - min.x - padX * 2;
    float y = min.y + padY - S(6);
    // The headline, as large as fits.
    const std::string head = upper(headline);
    float headSize = S(56);
    while (headSize > S(26) && measure(fonts_.display, headSize, head.c_str()).x > innerWidth)
        headSize -= S(1);
    // Misprinted in white; a coloured headline is plain, as the misprint's ghosts shimmer on colour.
    if (tint.r == kPaper.r && tint.g == kPaper.g && tint.b == kPaper.b)
        misprint(draw, fonts_.display, headSize, ImVec2(left, y), col(tint), head.c_str());
    else
        draw->AddText(fonts_.display, headSize, ImVec2(left, y), col(tint), head.c_str());
    y += headSize * 0.92f + S(8);
    y += captionBox(draw, ImVec2(left, y), innerWidth - S(8), narration, paper, aside) + S(18);
    // The same for a game that already holds Spidy, after "Не сейчас" (while nothing else keeps VR from
    // starting); and a stuck stop: after 20 s, the offer to end the session's process.
    offerCloseGame = offerCloseGame && reasons.empty();
    const bool offerForceStop = running && session_.stopRequested() &&
                                std::chrono::steady_clock::now() - session_.stopRequestedAt() > std::chrono::seconds(20);
    const bool offers = offerAdministrator || offerCloseGame || offerHelp || offerForceStop || offerCoffee;

    // At the bottom: which options VR starts with, and START VR over it. Between it and the caption: the details,
    // what can be done about it, then the session's three steps.
    const float lineHeight = S(88);
    const float lineY = max.y - padY - lineHeight;
    const float buttonHeight = S(70);
    const float buttonY = lineY - S(16) - buttonHeight;
    struct StepWords {
        const char* title;
        const char* text;
    };
    static constexpr StepWords words[] = {
        {"Шлем", "Наденьте и подключите к этому ПК. Quest 3: откройте Virtual Desktop и подключитесь."},
        {"Игра", "Spidy запускает её. Её интро и меню видны на экране в шлеме."},
        {"Играть", "Выберите сохранение контроллерами. VR включается, как только вы начнёте играть."},
    };
    const float badgeSize = S(26), titleSize = S(17), textSize = S(14);
    const float textX = left + badgeSize + S(14), textWidth = innerWidth - badgeSize - S(14);
    float heights[3], full = S(14) * 2;
    for (int i = 0; i < 3; ++i) {
        heights[i] = std::max(badgeSize, titleSize + S(2) + measure(fonts_.body, textSize, words[i].text, textWidth).y);
        full += heights[i];
    }
    // The details in as many whole lines as there is room for (up to five before the steps give way): first the
    // steps' words go, then the steps, as what went wrong may show nowhere else in a short window.
    const float offersHeight = offers ? ImGui::GetFrameHeight() + S(18) : 0;
    const float room = buttonY - S(24) - y - offersHeight, compact = badgeSize * 3 + S(10) * 2;
    const float detailSize = S(14.5f);
    const float detailFull = detail.empty() ? 0 : measure(fonts_.body, detailSize, detail.c_str(), innerWidth).y + S(16);
    const float detailNeed = std::min(detailFull, detailSize * 5 + S(16));
    const bool spoken = full + detailNeed <= room, shown = spoken || compact + detailNeed <= room;
    const float stepsHeight = spoken ? full : shown ? compact : 0;
    const float lines = std::floor((std::min(detailFull, room - stepsHeight) - S(16)) / detailSize);
    if (lines > 0) {
        draw->PushClipRect(ImVec2(left, y), ImVec2(left + innerWidth, y + lines * detailSize), true);
        draw->AddText(fonts_.body, detailSize, ImVec2(left, y), col(kPaper), detail.c_str(), nullptr, innerWidth);
        draw->PopClipRect();
    }
    if (lines > 0)
        y += lines * detailSize + S(16);
    // What can be done about it.
    if (offers) {
        ImGui::SetCursorScreenPos(ImVec2(left, y));
        bool first = true;
        const auto offer = [&](const char* label, Ink ink, const char* icon) {
            if (!first)
                ImGui::SameLine(0, S(10));
            first = false;
            const float iconWidth = icon && fonts_.icons ? measure(fonts_.label, S(15), icon).x + S(8) : 0;
            return button(label, spacedWidth(fonts_.label, S(15), upper(label).c_str(), 0.05f) + iconWidth + S(30),
                          ink, icon);
        };
        if (offerAdministrator) {
            if (offer("Перезапустить от администратора", Ink::primary, nullptr))
                restartElevated();
            if (ImGui::IsItemHovered())
                tip("Windows попросит разрешение. Spidy откроется снова; закройте игру и нажмите ЗАПУСТИТЬ VR.");
        }
        if (offerCloseGame) {
            if (offer("Закрыть игру и запустить VR", Ink::primary, nullptr))
                start(true);
            if (ImGui::IsItemHovered())
                tip("Spidy закроет игру, как её кнопка выхода (игра сохранится), затем запустит её и VR снова.");
        }
        if (offerHelp) {
            if (offer("Скопировать журнал", Ink::plain, nullptr))
                copyLog();
            if (offer("Спросить в Discord", Ink::plain, nullptr))
                openUrl(kDiscordUrl);
        }
        if (offerForceStop) {
            if (offer("Принудительно остановить", Ink::plain, nullptr))
                session_.forceStop();
            if (ImGui::IsItemHovered())
                tip("Немедленно завершает сессию лаунчера. Перезапустите игру перед следующей сессией VR.");
        }
        if (offerCoffee && offer("Купите мне кофе", Ink::support, kHeart))
            openUrl(kKofiUrl);
        y += offersHeight;
    }
    float stepY = y;
    for (int i = 0; i < (shown ? 3 : 0); ++i) {
        const Step state = steps[i];
        const float height = spoken ? heights[i] : badgeSize, gap = spoken ? S(14) : S(10);
        const ImVec2 b(left, stepY), bEnd(left + badgeSize, stepY + badgeSize);
        const ImVec2 c((b.x + bEnd.x) * 0.5f, (b.y + bEnd.y) * 0.5f);
        // The thread down to the next step.
        if (i < 2)
            draw->AddLine(ImVec2(c.x, bEnd.y), ImVec2(c.x, stepY + height + gap),
                          col(state == Step::done ? kCyan : kLine), S(2));
        // A square in the step's colour: drawn round what is to come, filled only for a fault.
        const Rgb edge = state == Step::done     ? kCyan
                         : state == Step::active ? kYellow
                         : state == Step::failed ? kRed
                                                 : kLine;
        draw->AddRectFilled(b, bEnd, col(state == Step::failed ? kRed : kSurfaceHigh));
        draw->AddRect(b, bEnd, col(edge), 0, 0, S(2));
        const float r = badgeSize * 0.5f, w = S(2.4f);
        if (state == Step::done) {
            draw->PathLineTo(ImVec2(c.x - r * 0.42f, c.y + r * 0.02f));
            draw->PathLineTo(ImVec2(c.x - r * 0.1f, c.y + r * 0.34f));
            draw->PathLineTo(ImVec2(c.x + r * 0.46f, c.y - r * 0.32f));
            draw->PathStroke(col(kCyan), 0, w);
        } else if (state == Step::failed) {
            draw->AddLine(ImVec2(c.x - r * 0.34f, c.y - r * 0.34f), ImVec2(c.x + r * 0.34f, c.y + r * 0.34f),
                          col(kWhite), w);
            draw->AddLine(ImVec2(c.x + r * 0.34f, c.y - r * 0.34f), ImVec2(c.x - r * 0.34f, c.y + r * 0.34f),
                          col(kWhite), w);
        } else {
            const char number[2] = {static_cast<char>('1' + i), 0};
            const float numberSize = S(17);
            const ImVec2 numberExtent = measure(fonts_.label, numberSize, number);
            draw->AddText(fonts_.label, numberSize, ImVec2(c.x - numberExtent.x * 0.5f, c.y - numberSize * 0.54f),
                          col(state == Step::active ? kYellow : kPaperDim), number);
        }
        const ImU32 titleColor = col(state == Step::pending ? kPaperDim : state == Step::active ? kYellow : kPaper);
        const float titleY = spoken ? stepY - S(2) : c.y - titleSize * 0.54f;
        spacedText(draw, fonts_.label, titleSize, ImVec2(textX, titleY), titleColor, upper(words[i].title).c_str(),
                   0.06f);
        if (spoken)
            draw->AddText(fonts_.body, textSize, ImVec2(textX, stepY + titleSize + S(1)), col(kPaperDim),
                          words[i].text, nullptr, textWidth);
        stepY += height + gap;
    }
    const float stepsBottom = stepY;

    // START VR, the one red thing, on a dark red drop; STOP VR keylined in red.
    ImGui::SetCursorScreenPos(ImVec2(left, buttonY));
    const float stickerDrop = std::round(std::max(S(4), buttonHeight * 0.07f));
    const ImVec2 buttonSize(innerWidth - stickerDrop, buttonHeight);
    const Paint stop{col(kSurfaceHigh), col(kSurfaceHover), col(kPaper), col(kRedLift), 0};
    if (!running) {
        if (sticker("##start", kPlay, "Запустить VR", nullptr, buttonSize,
                    {col(kRed), col(kRedLift), col(kWhite), col(kRedDrop), col(kRedDrop)}, reasons.empty()))
            start();
        if (!reasons.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            std::string why;
            for (const auto& r : reasons)
                why += (why.empty() ? "" : "\n") + r;
            tip(why.c_str());
        }
    } else if (!session_.stopRequested()) {
        if (sticker("##stop", kStop, "Остановить VR", nullptr, buttonSize, stop))
            session_.requestStop();
    } else {
        sticker("##stopping", nullptr, "Остановка VR", nullptr, buttonSize, stop, false);
    }

    ImGui::SetCursorScreenPos(ImVec2(left, lineY));
    playProfile(innerWidth, running);
    // Behind it all, faint dots rising into the lower right corner: from under the steps to over the line
    // under START VR, wider than high.
    draw->ChannelsSetCurrent(0);
    const ImVec2 corner(max.x, lineY - S(10));
    const float reach = std::clamp(corner.y - stepsBottom, S(60), S(400));
    halftone(draw, ImVec2(max.x - reach * 1.8f, corner.y - reach), ImVec2(max.x - S(2), corner.y), S(10),
             col(kDotsStrong), [&](ImVec2 p) {
                 return 0.95f - std::hypot((corner.x - p.x) / 1.8f, corner.y - p.y) / reach;
             });
    draw->ChannelsMerge();
    ImGui::EndChild();
}

void App::shortcutBanner(float width) {
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float height = S(58);
    draw->AddRectFilled(at, ImVec2(at.x + width, at.y + height), col(kSurface));
    draw->AddRect(at, ImVec2(at.x + width, at.y + height), col(kLine));
    slanted(draw, ImVec2(at.x + S(20), at.y + height * 0.5f - S(9)), ImVec2(at.x + S(25), at.y + height * 0.5f + S(9)),
            col(kYellow));
    const char* message = shortcutMessage_.empty() ? "Установить Spidy на этот ПК: добавить Spidy VR на рабочий стол и в меню «Пуск»."
                                                   : shortcutMessage_.c_str();
    const float buttonWidth = S(150), textX = at.x + S(40);
    const float textWidth = width - (textX - at.x) - buttonWidth * 2 - S(40);
    const ImVec2 textSize = measure(fonts_.semibold, S(15), message, textWidth);
    draw->AddText(fonts_.semibold, S(15), ImVec2(textX, at.y + (height - textSize.y) * 0.5f), col(kPaper), message,
                  nullptr, textWidth);
    ImGui::SetCursorScreenPos(
        ImVec2(at.x + width - S(16) - buttonWidth * 2 - S(10), at.y + (height - ImGui::GetFrameHeight()) * 0.5f));
    if (button("Добавить ярлыки", buttonWidth, Ink::primary)) {
        std::string error;
        if (createShortcuts(error)) {
            settings_.shortcutsAsked = true;
            save();
        } else {
            shortcutMessage_ = error;
        }
    }
    ImGui::SameLine(0, S(10));
    if (button("Не сейчас", buttonWidth)) {
        settings_.shortcutsAsked = true;
        save();
    }
}

std::string App::updateBlocker() {
    if (installFolder_.empty())
        return "Этот лаунчер запущен из репозитория Spidy, который обновляет git.";
    if (session_.running())
        return "Сначала остановите VR.";
    if (!scan_.done || scanner_.busy() || headset_.state() == Outcome::running ||
        vcInstall_.state() == Outcome::running)
        return "Дождитесь окончания проверок этого ПК.";
    if (!scan_.writable)
        return "Spidy не может писать в своей папке. Перенесите папку Spidy, например, в «Документы».";
    return {};
}

float App::updateBanner(float width) {
    struct Button {
        const char* label;
        bool primary, enabled;
        std::string tip;
        std::function<void()> action;
    };
    const auto& release = update_.release;
    const UpdateState state = update_.state;
    const bool working = state == UpdateState::downloading || state == UpdateState::installing ||
                         state == UpdateState::installed;
    const bool offer = !installFolder_.empty() && release && !updateLater_ &&
                       (state == UpdateState::available || state == UpdateState::installFailed);
    if (!working && !offer && updatedFrom_.empty())
        return 0;
    std::string message;
    std::vector<Button> buttons;
    const bool failed = offer && state == UpdateState::installFailed;
    if (working) {
        const char* version = release->version.c_str();
        if (state == UpdateState::downloading) {
            const double total = static_cast<double>(std::max<uint64_t>(update_.total, 1));
            message = format("Загрузка Spidy %s...  %.0f%%  (%.1f из %.1f МБ)", version,
                             100.0 * update_.received / total, update_.received / 1048576.0, total / 1048576.0);
            buttons.push_back({"Отмена", false, true, "", [&] { updater_.cancel(); }});
        } else {
            message = format(state == UpdateState::installing ? "Установка Spidy %s..."
                                                              : "Spidy %s установлен. Запускаю...",
                             version);
        }
    } else if (offer) {
        std::string changes;
        for (size_t i = 0; i < release->changes.size() && i < 12; ++i)
            changes += (changes.empty() ? "\xE2\x80\xA2  " : "\n\xE2\x80\xA2  ") + release->changes[i];
        const std::string page = release->page.empty() ? kReleasesUrl : release->page;
        const std::string blocker = updateBlocker();
        message = failed ? format("Не удалось обновить до Spidy %s: %s", release->version.c_str(), update_.message.c_str())
                         : format("Вышла Spidy %s: у вас %s. Обновление займёт несколько секунд; настройки и отчёты сохранятся.",
                                  release->version.c_str(), kVersion);
        buttons.push_back({"Что нового", false, true, changes, [page] { openUrl(page.c_str()); }});
        buttons.push_back({failed ? "Повторить" : "Обновить сейчас", true, blocker.empty(), blocker,
                           [&] { updater_.install(); }});
        buttons.push_back({"Позже", false, true, "", [&] { updateLater_ = true; }});
    } else {
        message = format("Spidy обновлён: %s до %s.", updatedFrom_.c_str(), kVersion);
        const std::string page = std::string(kReleasesUrl) + "/tag/v" + kVersion;
        buttons.push_back({"Что нового", false, true, "", [page] { openUrl(page.c_str()); }});
        buttons.push_back({"OK", false, true, "", [&] { updatedFrom_.clear(); }});
    }

    // A strip of violet, the one big colour field, with the release as a new issue.
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const std::string issue = working ? "No. " + release->version : failed ? "Обновление не удалось" : offer ? "Новая проблема" : "Обновлено";
    const float stampSize = S(14.5f);
    const float stampWidth = spacedWidth(fonts_.label, stampSize, upper(issue).c_str(), 0.06f) + stampSize * 1.2f;
    const float buttonWidth = S(124), gap = S(10);
    const float buttonsWidth = buttons.empty() ? 0 : static_cast<float>(buttons.size()) * (buttonWidth + gap) - gap;
    const float textX = at.x + S(18) + stampWidth + S(16);
    const float textWidth = at.x + width - S(18) - (buttons.empty() ? 0 : buttonsWidth + S(18)) - textX;
    const ImVec2 textSize = measure(fonts_.semibold, S(15), message.c_str(), textWidth);
    const float height = std::max(S(58), textSize.y + S(30));
    const ImVec2 end(at.x + width, at.y + height);
    draw->AddRectFilled(at, end, col(kSurface));
    halftone(draw, ImVec2(end.x - S(320), at.y + S(2)), ImVec2(end.x - S(2), end.y - S(2)), S(8), col(kDots),
             [&](ImVec2 p) { return 0.9f - std::hypot(end.x - p.x, end.y - p.y) / S(320); });
    draw->AddRect(at, end, col(kLine));
    // The release as a new issue, stamped: red to take, yellow when it failed, cyan once it is in.
    const Rgb tint = failed ? kYellow : offer ? kRedLift : working ? kPaperDim : kCyan;
    stamp(draw, ImVec2(at.x + S(18), at.y + height * 0.5f), issue.c_str(), col(kSurface), col(tint), col(tint),
          stampSize, -2);
    draw->AddText(fonts_.semibold, S(15), ImVec2(textX, at.y + (height - textSize.y) * 0.5f), col(kPaper),
                  message.c_str(), nullptr, textWidth);
    if (state == UpdateState::downloading && update_.total) {
        const float done =
            std::clamp(static_cast<float>(static_cast<double>(update_.received) / update_.total), 0.f, 1.f);
        const float left = textX, right = textX + textWidth, y = end.y - S(10);
        draw->AddRectFilled(ImVec2(left, y), ImVec2(right, y + S(4)), col(kInk));
        draw->AddRectFilled(ImVec2(left, y), ImVec2(left + (right - left) * done, y + S(4)), col(kYellow));
    }
    float x = end.x - S(18) - buttonsWidth;
    for (const auto& b : buttons) {
        ImGui::SetCursorScreenPos(ImVec2(x, at.y + (height - ImGui::GetFrameHeight()) * 0.5f));
        ImGui::PushID(b.label);
        ImGui::BeginDisabled(!b.enabled);
        const bool clicked = button(b.label, buttonWidth, b.primary ? Ink::primary : Ink::plain);
        ImGui::EndDisabled();
        if (!b.tip.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            tip(b.tip.c_str());
        ImGui::PopID();
        if (clicked)
            b.action();
        x += buttonWidth + gap;
    }
    return height;
}

void App::setupRow(Mark mark, const char* title, const std::string& detail, float actionWidth,
                   const std::function<void()>& action, bool last) {
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    const float textX = at.x + S(36);
    const float textWidth = width - S(36) - (actionWidth > 0 ? actionWidth + S(16) : 0);
    const std::string name = upper(title);
    const float titleSize = S(16.5f), detailSize = S(14);
    const ImVec2 detailExtent = measure(fonts_.body, detailSize, detail.c_str(), textWidth);
    const float height = std::max(S(54), S(10) + titleSize + S(2) + detailExtent.y + S(10));
    statusMark(draw, ImVec2(at.x + S(11), at.y + S(10) + titleSize * 0.5f), mark);
    spacedText(draw, fonts_.label, titleSize, ImVec2(textX, at.y + S(9)), col(kPaper), name.c_str(), 0.04f);
    draw->AddText(fonts_.body, detailSize, ImVec2(textX, at.y + S(10) + titleSize + S(2)), col(kPaperDim),
                  detail.c_str(), nullptr, textWidth);
    if (action) {
        ImGui::SetCursorScreenPos(ImVec2(at.x + width - actionWidth, at.y + (height - ImGui::GetFrameHeight()) * 0.5f));
        ImGui::PushID(title);
        ImGui::PushItemWidth(actionWidth);
        action();
        ImGui::PopItemWidth();
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + height));
    ImGui::Dummy(ImVec2(width, 0));
    if (!last)
        draw->AddLine(ImVec2(textX, at.y + height - S(0.5f)), ImVec2(at.x + width, at.y + height - S(0.5f)), col(kLine));
}

void App::setupCard(float width) {
    if (!beginCard("##setup", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY))
        return endCard();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), 0));
    cardTitle("Этот ПК", S(116));
    ImGui::BeginDisabled(scanner_.busy() || session_.running());
    if (button("Проверить снова", S(116), Ink::plain, kRefresh))
        rescan();
    ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, S(4)));
    const bool running = session_.running();

    // The game.
    {
        Mark mark = Mark::busy;
        std::string detail = "Поиск игры...";
        const std::string path = narrow(scan_.gameExe);
        if (scan_.done && scan_.gameExe.empty()) {
            mark = Mark::error;
            detail = scan_.epicFound ? "Epic Games Store установил её, но неизвестно куда. Укажите Spidy путь к Spider-Man.exe."
                                     : "Не найдена в библиотеках Steam или Epic Games Store. Укажите Spidy путь к Spider-Man.exe.";
        } else if (scan_.done) {
            switch (scan_.build) {
            case Build::checking:
            case Build::unknown: detail = "Проверка версии игры...  " + path; break;
            case Build::supported:
                mark = Mark::ok;
                detail = (scan_.gameSource == "Steam" ? "Steam, поддерживаемая версия" : "Поддерживаемая версия, " + scan_.gameSource) +
                         (scan_.gameRunning ? ", запущена сейчас" : "") + "\n" + path;
                break;
            case Build::sameVersion:
                mark = Mark::warning;
                detail = "Версия " + scan_.gameVersion + ", но не файл Steam (" + scan_.gameSource +
                         "): Spidy попробует её и остановится с кодом, если код игры отличается" +
                         (scan_.gameRunning ? ". Запущена сейчас" : "") + "\n" + path;
                break;
            case Build::unsupported:
                mark = Mark::error;
                detail = scan_.gameSource == "Epic Games Store"
                             ? "Epic Games Store, версия " + scan_.gameVersion + ". Spidy работает с версией " +
                                   scan_.expectedVersion + ".\n" + path
                             : spidy::launcher::unsupportedGame(scan_.gameVersion, scan_.expectedVersion,
                                                                scan_.steamApp) +
                                   "\n" + path;
                break;
            case Build::unreadable:
                mark = Mark::error;
                detail = "Spidy не удалось прочитать этот файл.\n" + path;
                break;
            }
        }
        setupRow(mark, "Marvel's Spider-Man Remastered", detail, S(116), [&] {
            ImGui::BeginDisabled(running || !scan_.done);
            if (button(scan_.gameExe.empty() ? "Обзор..." : "Изменить...", S(116))) {
                if (auto chosen = browseForGame(window_, scan_.gameExe)) {
                    settings_.gameExe = *chosen;
                    save();
                    rescan();
                }
            }
            ImGui::EndDisabled();
        });
    }
    // The VR runtime.
    {
        const Runtime* chosen = runtime();
        const bool automatic = settings_.runtime == kAutoRuntime;
        Mark mark = scan_.done ? Mark::ok : Mark::busy;
        std::string detail = "Поиск сред выполнения VR...";
        if (scan_.done && scan_.runtimes.empty()) {
            mark = Mark::error;
            detail = "Среда OpenXR не установлена. Для Quest 3: установите Virtual Desktop (проверено). SteamVR и приложение Meta Quest Link тоже дают свою среду.";
        } else if (scan_.done && automatic) {
            detail = "Автоматически: VR запускается в среде, к которой подключён шлем (Virtual Desktop, иначе SteamVR или Meta Quest Link, если запущены, иначе активная в Windows).";
        } else if (chosen) {
            mark = chosen->tested ? Mark::ok : Mark::info;
            detail = chosen->tested ? "Проверено с Quest 3 через Virtual Desktop."
                     : chosen->name == "SteamVR"
                         ? "Играли с Quest 3 через Steam Link; другие шлемы SteamVR должны работать."
                         : chosen->name + " ещё не проверена со Spidy. Должна работать; возможны шероховатости.";
            if (chosen->active)
                detail += " Активная среда VR в Windows.";
        }
        setupRow(mark, "Среда выполнения VR", detail, S(210), [&] {
            if (scan_.runtimes.empty()) {
                if (button("Скачать Virtual Desktop", S(210), Ink::plain, kOpen))
                    openUrl("https://www.vrdesktop.net/");
                return;
            }
            ImGui::BeginDisabled(running);
            ImGui::PushFont(fonts_.semibold, 14);
            if (ImGui::BeginCombo("##runtime", automatic ? "Автоматически" : chosen ? chosen->name.c_str() : "Выбрать...")) {
                if (ImGui::Selectable("Автоматически  (рекомендуется)", automatic)) {
                    settings_.runtime = kAutoRuntime;
                    headset_.reset();
                    save();
                }
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                    tip("Каждая сессия опрашивает среды о вашем шлеме и использует ту, где он есть.");
                for (const auto& r : scan_.runtimes) {
                    const std::string label = r.name + (r.tested ? "  (проверено)" : "") + "##" + narrow(r.manifest);
                    if (ImGui::Selectable(label.c_str(), chosen == &r)) {
                        settings_.runtime = r.manifest;
                        headset_.reset();
                        save();
                    }
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                        tip(narrow(r.manifest).c_str());
                }
                ImGui::EndCombo();
            }
            ImGui::PopFont();
            ImGui::EndDisabled();
        });
    }
    // The headset.
    {
        const Outcome state = headset_.state();
        const Runtime* chosen = runtime();
        const bool automatic = settings_.runtime == kAutoRuntime;
        Mark mark = Mark::info;
        std::string detail = "Подключите его к этому ПК, затем проверьте здесь (необязательно: «Запустить VR» тоже проверяет).";
        if (chosen && chosen->name == "SteamVR" && state == Outcome::idle)
            detail += " Проверка запускает SteamVR.";
        else if (automatic && state == Outcome::idle)
            detail += " Проверка покажет, в какой среде он есть.";
        if (state == Outcome::running) {
            mark = Mark::busy;
            detail = headset_.summary();
        } else if (state == Outcome::ok) {
            mark = Mark::ok;
            detail = headset_.summary();
        } else if (state == Outcome::error) {
            mark = Mark::warning;
            detail = headset_.summary();
        }
        setupRow(mark, "Шлем", detail, S(116), [&] {
            ImGui::BeginDisabled(running || (!chosen && !automatic) || (automatic && scan_.python.empty()) ||
                                 state == Outcome::running || scan_.root.empty() || !scan_.missing.empty());
            if (button("Проверить", S(116)))
                headset_.start(scan_.root, automatic ? std::wstring(kAutoRuntime) : chosen->manifest, scan_.python);
            ImGui::EndDisabled();
        });
    }
    const Outcome install = vcInstall_.state();
    const bool filesOk = !scan_.root.empty() && scan_.missing.empty() && !scan_.python.empty() && scan_.writable;
    if (scan_.done && scan_.vcCurrent && filesOk && install != Outcome::running && install != Outcome::warning) {
        const std::string detail =
            format("Среда Visual C++ %s  ·  Python %s", scan_.vcVersion.c_str(),
                   scan_.pythonVersion.empty() ? "найдено" : scan_.pythonVersion.c_str());
        setupRow(Mark::ok, "Windows и файлы Spidy", detail, S(116), [&] {
            if (button("Открыть папку", S(116), Ink::plain, kFolder))
                openPath(scan_.root);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                tip(narrow(scan_.root).c_str());
        }, true);
        ImGui::PopStyleVar();
        endCard();
        return;
    }
    // Visual C++ runtime.
    {
        Mark mark = scan_.done ? Mark::ok : Mark::busy;
        std::string detail = "Проверка...";
        bool offer = false;
        if (install == Outcome::running) {
            mark = Mark::busy;
            detail = vcInstall_.message();
        } else if (scan_.done && scan_.vcCurrent) {
            detail = "Среда Microsoft Visual C++ " + scan_.vcVersion + ".";
            if (install == Outcome::warning) {
                mark = Mark::warning;
                detail = vcInstall_.message();
            }
        } else if (scan_.done) {
            mark = Mark::error;
            offer = true;
            detail = scan_.vcInstalled ? "Версия " + scan_.vcVersion + " слишком стара для модулей Spidy (нужна 14.40 или новее)."
                                       : "Отсутствует. Модулям Spidy нужна среда Microsoft Visual C++.";
            if (install == Outcome::error)
                detail += " " + vcInstall_.message();
        }
        setupRow(mark, "Среда Visual C++", detail, offer ? S(116) : 0, offer ? std::function<void()>([&] {
            ImGui::BeginDisabled(running);
            if (button(scan_.vcInstalled ? "Обновить" : "Установить", S(116), Ink::primary))
                vcInstall_.start();
            ImGui::EndDisabled();
        }) : std::function<void()>());
    }
    // Spidy's own files.
    {
        Mark mark = Mark::busy;
        std::string detail = "Проверка...";
        if (scan_.done) {
            mark = Mark::error;
            if (scan_.root.empty()) {
                detail = "Папка tools отсутствует. Распакуйте весь zip Spidy и запустите лаунчер из этой папки.";
            } else if (!scan_.missing.empty()) {
                detail = "Отсутствует:";
                for (const auto& name : scan_.missing)
                    detail += " " + name;
                detail += ". Распакуйте zip снова; некоторые антивирусы удаляют эти файлы.";
            } else if (scan_.python.empty()) {
                detail = "Python не найден (python\\python.exe в папке Spidy).";
            } else if (!scan_.writable) {
                detail = "Spidy не может писать в своей папке. Перенесите папку Spidy, например, в «Документы».";
            } else {
                mark = Mark::ok;
                detail = "Все модули на месте; Python " +
                         (scan_.pythonVersion.empty() ? std::string("найдено") : scan_.pythonVersion) + ".";
            }
        }
        setupRow(mark, "Файлы Spidy", detail, S(116), [&] {
            if (button("Открыть папку", S(116), Ink::plain, kFolder))
                openPath(scan_.root.empty() ? std::filesystem::current_path().wstring() : scan_.root);
        }, true);
    }
    ImGui::PopStyleVar();
    endCard();
}

void App::logCard(ImVec2 size) {
    if (!beginCard("##log", size)) {
        endCard();
        return;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(8), 0));
    const float copyWidth = S(96), reportsWidth = S(116), summaryWidth = S(200);
    cardTitle("Журнал сессии", copyWidth + S(8) + reportsWidth + S(8) + summaryWidth);
    ImGui::BeginDisabled(log_.empty());
    if (button("Копировать", copyWidth, Ink::plain, kCopy))
        copyLog();
    ImGui::EndDisabled();
    ImGui::SameLine(0, S(8));
    if (button("Отчёты", reportsWidth, Ink::plain, kFolder) && !scan_.root.empty())
        openPath((std::filesystem::path(scan_.root) / L"reports").wstring());
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        tip("Каждая сессия оставляет там отчёт: приложите его к сообщению об ошибке.");
    ImGui::SameLine(0, S(8));
    // For a help post: what a helper asks first, ready to paste. The button says so for two seconds.
    const bool copied = ImGui::GetTime() - summaryCopied_ < 2;
    if (button(copied ? "Скопировано###summary" : "Копировать для Discord###summary", summaryWidth, Ink::plain, kCopy)) {
        ImGui::SetClipboardText(summary().c_str());
        summaryCopied_ = ImGui::GetTime();
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        tip("Копирует версию Spidy, шлем, ПК и прошлую сессию в несколько строк: вставьте их в своё "
            "сообщение в Discord.");
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(0, S(8)));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, vec(kWell));
    ImGui::PushStyleColor(ImGuiCol_Border, vec(kLine));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(14), S(12)));
    ImGui::BeginChild("##lines", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_HorizontalScrollbar);
    if (log_.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, S(8)));
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted("Сессия показывается здесь построчно, как только запускается VR.");
        ImGui::TextUnformatted("Что-то пошло не так? «Копировать» кладёт эти строки в буфер обмена: "
                               "опубликуйте их в Discord с описанием.");
        ImGui::PopTextWrapPos();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
    } else {
        ImGui::PushFont(fonts_.mono, 13);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, S(3)));
        const bool atBottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - S(4);
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(log_.size()));
        while (clipper.Step())
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                const auto& line = log_[i];
                const Rgb tint = line.kind == LineKind::error     ? kRedLift
                                 : line.kind == LineKind::warning ? kYellow
                                 : line.kind == LineKind::good    ? kCyan
                                                                  : kLogText;
                ImGui::PushStyleColor(ImGuiCol_Text, vec(tint));
                ImGui::TextUnformatted(line.text.c_str());
                ImGui::PopStyleColor();
            }
        if (scrollLog_ && atBottom)
            ImGui::SetScrollHereY(1.0f);
        scrollLog_ = false;
        ImGui::PopStyleVar();
        ImGui::PopFont();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
    endCard();
}

void App::option(const char* title, const char* help, float controlWidth, const std::function<void()>& control,
                 bool warning) {
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    // A rule between rows, none above the card's first.
    if (!firstOption_)
        draw->AddLine(start, ImVec2(start.x + width, start.y), col(kLine));
    const ImVec2 at(start.x, start.y + (firstOption_ ? S(4) : S(12)));
    firstOption_ = false;
    const float textWidth = width - controlWidth - S(16);
    const ImVec2 titleSize = measure(fonts_.semibold, S(15.5f), title, textWidth);
    const ImVec2 helpSize = measure(fonts_.body, S(13.5f), help, textWidth);
    draw->AddText(fonts_.semibold, S(15.5f), at, col(kPaper), title, nullptr, textWidth);
    draw->AddText(fonts_.body, S(13.5f), ImVec2(at.x, at.y + titleSize.y + S(2)), col(warning ? kYellow : kPaperDim),
                  help, nullptr, textWidth);
    const float height = std::max(titleSize.y + S(2) + helpSize.y, ImGui::GetFrameHeight());
    ImGui::SetCursorScreenPos(ImVec2(at.x + width - controlWidth,
                                     at.y + std::max(0.f, (titleSize.y - ImGui::GetFrameHeight()) * 0.5f) - S(1)));
    ImGui::PushID(title);
    ImGui::PushItemWidth(controlWidth);
    control();
    ImGui::PopItemWidth();
    ImGui::PopID();
    ImGui::SetCursorScreenPos(ImVec2(start.x, at.y + height + S(12)));
    ImGui::Dummy(ImVec2(width, 0));
}

void App::options(ImVec2 origin, ImVec2 size) {
    const float navigation = S(168), navigationGap = S(18);
    ImGui::SetCursorScreenPos(origin);
    ImGui::BeginChild("##optionsNavigation", ImVec2(navigation, size.y), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoBackground);
    ImGui::PushFont(fonts_.semibold, 15);
    // Buttons keep the label inset and vertically centered inside the whole row.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(S(12), 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, S(3));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, S(4)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
    for (size_t i = 0; i < spidy::vr_settings::categoryCount + 2; ++i) {
        const char* title = i < spidy::vr_settings::categoryCount ? spidy::vr_settings::screens()[i].title
                            : i == spidy::vr_settings::categoryCount ? "Профили" : "Диагностика";
        const bool selected = optionPage_ == static_cast<int>(i);
        ImGui::PushStyleColor(ImGuiCol_Button,
                              selected ? ImGui::GetStyleColorVec4(ImGuiCol_Header) : ImVec4(0, 0, 0, 0));
        if (ImGui::Button(title, ImVec2(ImGui::GetContentRegionAvail().x, S(40))))
            optionPage_ = static_cast<int>(i);
        ImGui::PopStyleColor();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(5);
    ImGui::PopFont();
    ImGui::EndChild();
    ImGui::SetCursorScreenPos(ImVec2(origin.x + navigation + navigationGap, origin.y));
    // Each screen keeps its own scroll position; navigation stays visible.
    ImGui::PushID(optionPage_);
    ImGui::BeginChild("##optionsScroll", ImVec2(size.x - navigation - navigationGap, size.y),
                      ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
    const ImVec2 base = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ScrollbarSize - S(6);
    const float gap = S(18);
    float top = base.y;
    const bool running = session_.running();
    if (running) {
        top += captionBox(ImGui::GetWindowDrawList(), ImVec2(base.x, top + S(4)), width - S(8),
                          "Эти параметры применяются при запуске VR. Чтобы изменить их сейчас, поставьте паузу в "
                          "шлеме: «Настройки», затем категория VR.",
                          Caption::narrator) +
               S(4) + gap;
    }
    if (profileWarning_ && !profileStatus_.empty() && ImGui::GetTime() < profileStatusUntil_ &&
        optionPage_ != static_cast<int>(spidy::vr_settings::categoryCount)) {
        top += captionBox(ImGui::GetWindowDrawList(), ImVec2(base.x, top), width - S(8),
                          profileStatus_, Caption::narrator) + gap;
    }
    ImGui::BeginDisabled(running);
    if (optionPage_ == static_cast<int>(spidy::vr_settings::categoryCount)) {
        ImGui::SetCursorScreenPos(ImVec2(base.x, top));
        profileCard(width);
        top = ImGui::GetItemRectMax().y + gap;
    }

    auto& o = settings_.options;
    bool changed = false;
    // A value the list does not have shows as the nearest one.
    const auto stepCombo = [&](const char* id, const char* const* labels, const int* values, int count, int* value) {
        int index = 0;
        for (int i = 1; i < count; ++i)
            if (std::abs(values[i] - *value) < std::abs(values[index] - *value))
                index = i;
        ImGui::PushFont(fonts_.semibold, 14);
        if (ImGui::Combo(id, &index, labels, count)) {
            *value = values[index];
            changed = true;
        }
        ImGui::PopFont();
    };
    // The settings no launcher option carries, which the game module keeps in spidy_vr.ini (tabOnly_): the
    // tab's own choices, so the two always offer the same steps.
    using spidy::vr_settings::Item;
    bool tabChanged = false;
    const auto tabCombo = [&](const char* id, Item item) {
        std::vector<std::string> labels;
        for (const auto& row : spidy::vr_settings::rows())
            if (row.item == item)
                for (const char* choice : row.choices)
                    labels.push_back(launcherCase(choice));
        std::vector<const char*> texts;
        for (const auto& label : labels)
            texts.push_back(label.c_str());
        int index = spidy::vr_settings::choice(item, tabOnly_);
        ImGui::PushFont(fonts_.semibold, 14);
        if (ImGui::Combo(id, &index, texts.data(), static_cast<int>(texts.size())))
            tabChanged |= spidy::vr_settings::choose(item, index, tabOnly_);
        ImGui::PopFont();
    };
    const auto tabToggle = [&](const char* id, Item item) {
        bool on = spidy::vr_settings::choice(item, tabOnly_) != 0;
        if (toggle(id, &on))
            tabChanged |= spidy::vr_settings::choose(item, on ? 1 : 0, tabOnly_);
    };
    const auto settingOption = [&](Item item, const char* title, const char* help, float controlWidth,
                                   const std::function<void()>& control) {
        auto values = tabOnly_;
        values.smoothTurn = o.smoothTurn;
        values.airWebs = o.airWebs;
        values.flips = o.flips;
        values.haptics = o.haptics;
        values.bodyHaptics = o.bodyHaptics;
        values.hud = o.hud;
        const char* reason = spidy::vr_settings::inactiveReason(item, values);
        if (o.stockMonitorView && (item == Item::recordingFov || item == Item::recordingSmoothing))
            reason = "Выключите обычную камеру на мониторе в «Диагностике».";
        const std::string explanation = reason ? std::string(reason) + " " + help : help;
        option(title, explanation.c_str(), controlWidth, [&] {
            ImGui::BeginDisabled(reason != nullptr);
            control();
            ImGui::EndDisabled();
        }, reason != nullptr);
    };
    const bool twoColumns = width >= S(950);
    const float columnWidth = twoColumns ? (width - gap) * 0.5f : width;
    float columnY[2] = {top, top};
    const auto group = [&](int page, int column, const char* title, const std::function<void()>& rows) {
        if (optionPage_ != page)
            return;
        if (!twoColumns)
            column = 0;
        ImGui::SetCursorScreenPos(ImVec2(base.x + column * (columnWidth + gap), columnY[column]));
        if (beginCard(title, ImVec2(columnWidth, 0), ImGuiChildFlags_AutoResizeY)) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), 0));
            cardTitle(title);
            ImGui::Dummy(ImVec2(0, S(8)));
            rows();
            ImGui::PopStyleVar();
        }
        endCard();
        columnY[column] = ImGui::GetItemRectMax().y + gap;
    };
    group(0, 0, "Комфорт", [&] {
        settingOption(Item::comfortVignette, "Виньетка комфорта",
                      "Края обзора темнеют при раскачке, падении и повороте, так что город меньше мелькает по периферии. Помогает от укачивания.",
                      S(150), [&] { tabCombo("##vignette", Item::comfortVignette); });
        settingOption(Item::smoothTurn, "Плавный поворот", "Плавно поворачивает, пока вы держите правый стик; выкл. — поворот рывками.", S(150), [&] {
            stepCombo("##smooth", kSmoothTurns, kSmoothValues, static_cast<int>(std::size(kSmoothValues)),
                      &o.smoothTurn);
        });
        settingOption(Item::snapTurn, "Поворот рывками", "Насколько поворачивает рывок правого стика.", S(150), [&] {
            stepCombo("##snap", kSnapTurns, kSnapValues, static_cast<int>(std::size(kSnapValues)), &o.snapTurn);
        });
    });
    group(0, 0, "Первичная настройка", [&] {
        settingOption(Item::none, "Настройка в шлеме",
                      o.firstSetup ? "В следующей сессии на титульном экране откроются «Настройки» игры на СЕТАП SPIDY VR: стиль игры, кнопка паутины, комфорт, повороты, кат-сцены и ваше тело. Если начать играть раньше, оно появится через секунду после начала."
                                   : "Готово. «Настройки» > СЕТАП SPIDY VR на титульном экране или НАСТРОЙКА VR в меню паузы дают те же настройки. «Показать снова» откроет их на титульном экране следующей сессии.",
                      S(116), [&] {
                          if (!o.firstSetup && button("Показать снова", S(116))) {
                              o.firstSetup = true;
                              changed = true;
                          }
                      });
    });
    group(0, 1, "Ваше тело", [&] {
        // The T-pose calibration made in the headset; Redo forgets it, and the next session asks for it again.
        const bool calibrated = spidy::launcher::calibrated(o);
        const std::string calibration =
            calibrated ? format("Рост %.2f м (глаза на %.2f м), рука %.2f м, по вашей T-позе в шлеме. «Повторить» спросит снова при запуске VR.",
                                spidy::body_calibration::height(o.eyeHeightMm / 1000.f), o.eyeHeightMm / 1000.0,
                                o.armLengthMm / 1000.0)
            : o.calibrationPrompt
                ? std::string("При запуске VR встаньте в T-позу и удерживайте оба курка: Spider-Man возьмёт ваш рост и руки.")
                : std::string("Пропущено: рост берётся из шлема. «Спросить снова» запросит T-позу при запуске VR.");
        settingOption(Item::none, "Калибровка тела", calibration.c_str(), S(116), [&] {
            if ((calibrated || !o.calibrationPrompt) && button(calibrated ? "Повторить" : "Спросить снова", S(116))) {
                o.eyeHeightMm = o.armLengthMm = 0;
                o.calibrationPrompt = true;
                changed = true;
            }
        });
        settingOption(Item::height, "Рост", "Свой: размер Spider-Man и насколько игра сидя поднимает вас. Авто: по калибровке или шлему.",
               S(150), [&] { tabCombo("##height", Item::height); });
        settingOption(Item::seated, "Сидя", "Игра сидя: обзор и тело поднимаются до вашего роста стоя. Перецентрируйте шлем после того, как сядете.",
               S(42), [&] { tabToggle("##seated", Item::seated); });
    });
    group(1, 0, "Паутина и якоря", [&] {
        settingOption(Item::webStyle, "Стиль паутины", "Аркада: паутина проходит сквозь фонари, вывески и машины, а раскачка держится над улицей.", S(150),
               [&] {
                   static constexpr int styles[] = {0, 1};
                   int arcade = o.arcadeWebs ? 1 : 0;
                   stepCombo("##webStyle", kWebStyles, styles, 2, &arcade);
                   o.arcadeWebs = arcade != 0;
               });
        settingOption(Item::webButton, "Кнопка паутины", "Какая кнопка стреляет паутиной и держит её; другая подматывает и стреляет паутинными шарами.", S(150),
               [&] {
                   static constexpr int buttons[] = {0, 1};
                   int trigger = o.triggerWebs ? 1 : 0;
                   stepCombo("##webButton", kWebButtons, buttons, 2, &trigger);
                   o.triggerWebs = trigger != 0;
               });
        settingOption(Item::aimMarkers, "Маркеры прицела", "Показывать, куда попадёт паутина каждой руки.", S(42),
               [&] { changed |= toggle("##aim", &o.aimMarkers); });
        settingOption(Item::airWebs, "Паутина держится в воздухе",
               "Если рядом ничего нет, паутина всё равно держится на расстоянии «Дальность паутины»; выкл. — промах.", S(42),
               [&] { changed |= toggle("##air", &o.airWebs); });
        settingOption(Item::smartAnchor, "Умный якорь",
               "Если паутина в воздухе выключена, паутина, чуть промахнувшаяся, всё равно зацепится за ближайшую реальную поверхность.",
               S(42), [&] { tabToggle("##smartanchor", Item::smartAnchor); });
        settingOption(Item::webRange, "Дальность паутины", "Как далеко достаёт паутина; в воздухе она держится на этом расстоянии.", S(150),
               [&] { tabCombo("##webrange", Item::webRange); });
        settingOption(Item::webSpeed, "Скорость паутины",
               "Выкл. — паутина прилипает сразу; иначе она летит заметно, тянет только по прибытии и мягко ловит вас.",
               S(150), [&] { tabCombo("##webspeed", Item::webSpeed); });
    });
    group(1, 1, "Прицеливание", [&] {
        settingOption(Item::eyeAim, "Прицел глазами",
               "Паутинные шары и подтягивания направляются туда, куда смотрят глаза. Только там, где шлем и среда VR отслеживают глаза (Quest Pro, Varjo, Pimax Crystal...); в остальных местах прицел руками и головой, как раньше.",
               S(150), [&] { tabCombo("##eyeaim", Item::eyeAim); });
        settingOption(Item::webAimSource, "Прицел паутины (эксперимент)",
               "«Контроллер» — по контроллеру. «Предплечье модели» — по видимой руке, со смешиванием и пределом угла ниже. «Запястья» — быстрый путь к полному прицелу по предплечью, когда выбран «Контроллер».",
               S(150), [&] { tabCombo("##webaimsource", Item::webAimSource); });
        settingOption(Item::forearmBlend, "Смешивание предплечья",
               "При прицеле «ПРЕДПЛЕЧЬЕ МОДЕЛИ»: какую долю линии предплечья берёт паутина, от 0% (контроллера) до 100% (предплечья). По умолчанию 100%.",
               S(150), [&] { tabCombo("##forearmblend", Item::forearmBlend); });
        settingOption(Item::forearmAimLimit,
            "Предел прицела предплечья",
            "Насколько прицел «ПРЕДПЛЕЧЬЕ МОДЕЛИ» и «Запястья» могут уводить паутину с линии контроллера на предплечье. По умолчанию БЕЗ ПРЕДЕЛА; 35 градусов держат паутину у контроллера.",
            S(150), [&] { tabCombo("##forearmaimlimit", Item::forearmAimLimit); });
        settingOption(Item::wristShooters, "Стрельба с запястий",
               "Использует полный прицел по предплечью, когда прицел паутины — «Контроллер». «Предплечье модели» уже даёт это с настраиваемым смешиванием. Если тело не даёт позу руки, прицел возвращается к контроллеру.",
               S(42), [&] { tabToggle("##wristshooters", Item::wristShooters); });
        settingOption(Item::palmShooters, "Стрельба с ладоней",
               "Четверть оборота в сторону ладони к направлению прицела. Сочетается с прицелом предплечья и углом паутины.",
               S(42), [&] { tabToggle("##palmshooters", Item::palmShooters); });
        settingOption(Item::webAngle, "Угол паутины",
               "Наклоняет линию выхода паутины из рук вверх или вниз от линии контроллера, на 15–45 градусов. 0: по контроллеру, как раньше. Удары идут по контроллеру.",
               S(150), [&] { tabCombo("##webangle", Item::webAngle); });
    });
    group(1, 0, "Трюки с паутиной", [&] {
        settingOption(Item::webTie, "Паутинная стяжка (эксперимент)",
               "Заплетите врага, прикрепите одну паутину к стене, другую к нему, сведите руки и нажмите правый стик: он приклеен к стене. Вкл.: враг в паутине летит к вам только при рывке.",
               S(42), [&] { tabToggle("##webtie", Item::webTie); });
        settingOption(Item::webLines, "Паутинные линии (эксперимент)",
               "Прикрепите одну паутину к стене, другую к другой, сведите руки и нажмите правый стик: между ними натянется паутинная линия. Удерживайте его, чтобы прицелиться в линию, и отпустите, чтобы прыгнуть на неё; ходите, прыгайте и уклоняйтесь по ней. С включённой стяжкой враги висят под ней.",
               S(42), [&] { tabToggle("##weblines", Item::webLines); });
    });
    group(2, 0, "Ощущение раскачки", [&] {
        settingOption(Item::swingSpeed, "Предел скорости раскачки", "Как быстро раскачка может нести вас.", S(150), [&] {
            ImGui::PushFont(fonts_.semibold, 14);
            changed |= slider("##speed", &o.swingSpeed, 10, 65, "%d m/s");
            ImGui::PopFont();
        });
        settingOption(Item::weight, "Вес", "Насколько тяжёл ваш полёт при раскачке и после отпускания. 100% — реальная гравитация.", S(150), [&] {
            stepCombo("##weight", kWeights, kWeightValues, static_cast<int>(std::size(kWeightValues)), &o.weight);
        });
        settingOption(Item::elasticWeb, "Эластичная паутина", "Паутина растягивается под нагрузкой и ловит мягче; выше — мягче.", S(150),
               [&] { tabCombo("##elasticweb", Item::elasticWeb); });
        settingOption(Item::softRelease, "Мягкое отпускание", "Последняя тяга паутины плавно угасает при отпускании; выше — дольше.", S(150),
               [&] { tabCombo("##softrelease", Item::softRelease); });
        settingOption(Item::swingAssist, "Помощь раскачке",
               "При раскачке на стену вы замедляетесь до удара; направление остаётся вашим.", S(42),
               [&] { tabToggle("##swingassist", Item::swingAssist); });
    });
    group(2, 1, "Рогатки", [&] {
        settingOption(Item::webSlingshot, "Паутинная рогатка", "Без авто-прыжка: натяните две паутины, держите до вибрации, отпустите.",
               S(42), [&] { tabToggle("##webslingshot", Item::webSlingshot); });
        settingOption(Item::airSlingshot, "Воздушная рогатка (эксперимент)",
               "В воздухе с двумя натянутыми паутинами: удерживайте оба грипса, отведите обе руки назад до жужжания, затем отпустите для запуска по паутинам. Выкл.: отпускание в воздухе только освобождает, как раньше.",
               S(42), [&] { tabToggle("##airslingshot", Item::airSlingshot); });
        settingOption(Item::slingshotSpeed, "Скорость рогатки",
               "Как быстро запускает полный натяг: в пределах предела скорости раскачки или со своей скоростью.",
               S(150), [&] { tabCombo("##slingshotspeed", Item::slingshotSpeed); });
    });
    group(2, 1, "Жесты рук", [&] {
        settingOption(Item::betterClimbing, "Лучшее лазание", "Возьмите одну паутину обеими руками и тяните поочерёдно, чтобы подниматься по ней.",
               S(42), [&] { tabToggle("##betterclimbing", Item::betterClimbing); });
        settingOption(Item::singleHandYankStrength, "Сила рывка одной рукой",
               "Сколько скорости добавляет быстрый рывок паутины одной рукой. 100%, как раньше; рывки двумя руками не меняются.",
               S(150), [&] { tabCombo("##singlehandyank", Item::singleHandYankStrength); });
        settingOption(Item::twoHandZip, "Рывок паутиной двумя руками", "Обе паутины в одну точку: резко отведите обе руки назад, чтобы рвануть к ней.",
               S(42), [&] { tabToggle("##twohandzip", Item::twoHandZip); });
        settingOption(Item::ropeSteering, "Управление верёвкой",
               "Держите паутину и свободной рукой и тяните вбок, чтобы повернуть раскачку.", S(42),
               [&] { tabToggle("##ropesteering", Item::ropeSteering); });
    });
    group(3, 0, "Бег", [&] {
        settingOption(Item::nativeRun, "Родной бег (эксперимент)",
               "Спринт игры, перепрыгивания и бег по стенам. Начинается при пороге стика ниже; отпускается на 20 процентных пунктов раньше. «Бег Spidy» отдельно сохраняет скорость быстрого приземления.",
               S(42), [&] { tabToggle("##nativerun", Item::nativeRun); });
        settingOption(Item::nativeRunAt, "Родной бег при",
               "Насколько должен отклониться левый стик, чтобы РОДНОЙ БЕГ удерживал RT игры для спринта; отпускает на 20 пунктов ниже. 70%, как раньше.",
               S(150), [&] { tabCombo("##nativerunatpercent", Item::nativeRunAt); });
        settingOption(Item::runCurve, "Кривая бега (эксперимент)",
               "На земле левый стик достигает полного бега игры при 80% отклонения, отдавая больше скорости раньше. Выкл.: стик как есть, как раньше.",
               S(42), [&] { tabToggle("##runcurve", Item::runCurve); });
        settingOption(Item::steadyStates, "Устойчивые состояния (эксперимент)",
               "RT родного бега возвращается, только если его ничто не прерывало 0,15 с, так что бордюр, подсказка или вентиляция, мигнувшие на кадр, больше не сбрасывают и не поднимают его, а в бою он не включается. Выкл.: как раньше.",
               S(42), [&] { tabToggle("##steadystates", Item::steadyStates); });
        settingOption(Item::spidyRun, "Бег Spidy (эксперимент)",
               "Приземлитесь быстрее спринта игры (отпустив раскачку у улицы), и мод побежит вас с этой скоростью, как его бег по стенам: стик рулит без потери скорости, которая за несколько секунд спадает до спринта, после чего берёт верх бег игры (РОДНОЙ БЕГ). Стена впереди — обычный бег по стене. Выкл.: игру встречает каждое приземление, как раньше.",
               S(42), [&] { tabToggle("##spidyrun", Item::spidyRun); });
        settingOption(Item::spidyRunFromStanding, "Бег Spidy со стояния (эксперимент)",
               "С включённым бегом Spidy: удерживайте стик до упора мгновение на земле, и бег мода начнётся со стояния или шага, разгоняясь выше спринта игры, пока держите; отпустите — он сбавит до спринта и уступит бегу игры. Выкл.: бег Spidy начинается только с быстрого приземления, как раньше.",
               S(42), [&] { tabToggle("##spidyrunfromstanding", Item::spidyRunFromStanding); });
        settingOption(Item::spidyRunJump, "Прыжок в беге Spidy",
               "A во время бега Spidy или переноса с приземления на паутине — сразу прыжок с сохранением скорости, сделанный модом, а не ожидание, пока игра вернёт тело. Вкл. по умолчанию; выкл.: прыжок игры, когда она вернёт управление (до 0,2 с позже).",
               S(42), [&] { tabToggle("##spidyrunjump", Item::spidyRunJump); });
    });
    group(3, 1, "Прыжки и приземления", [&] {
        settingOption(Item::momentumLeap, "Разбежный прыжок (эксперимент)",
               "Заряженный прыжок (удерживайте A на земле) сохраняет скорость бега по ходу и добавляет заряд сверху; полный с быстрого бега — длинный прыжок. Выкл.: прыжок начинается с места, как раньше.",
               S(42), [&] { tabToggle("##runningleap", Item::momentumLeap); });
        settingOption(Item::earlyJump, "Ранний прыжок (эксперимент)",
               "БЫСТРОЕ НАЖАТИЕ: нажатие A прыгает при отпускании в течение 0,1 с вместо 0,18 с. БЕГ: это, а при спринте РОДНОГО БЕГА A прыгает в момент нажатия (без заряженного прыжка в спринте). ВЫКЛ.: как раньше.",
               S(150), [&] { tabCombo("##earlyjump", Item::earlyJump); });
        settingOption(Item::softLanding, "Мягкое приземление (эксперимент)",
               "Падая без паутины, вы замедляетесь до 9 м/с на последних 3 м (или 0,35 с) до земли, и игра приземляет вас мягко; поперечная скорость сохраняется. Выкл.: вы приземляетесь так же быстро, как падаете, как раньше.",
               S(42), [&] { tabToggle("##softlanding", Item::softLanding); });
        settingOption(Item::webLandingSmooth, "Мягкое приземление на паутине (эксперимент)",
               "Приземление с паутиной в руке, медленнее удара паутины: падение смягчается на последних метрах, скорость несёт вас по земле мгновение и спадает до бега трусцой, прежде чем возьмёт верх бег игры, а нога, задевшая землю, больше не останавливает и не перезапускает раскачку. Быстрее — тяжёлое приземление игры. Выкл.: как раньше.",
               S(42), [&] { tabToggle("##weblandingsmooth", Item::webLandingSmooth); });
        settingOption(Item::webLandingImpact, "Удар паутины при приземлении",
               "При мягком приземлении на паутине: приземление с этой скоростью или быстрее (м/с, вся скорость) — тяжёлое, игры. По умолчанию 24 м/с.",
               S(150), [&] { tabCombo("##weblandingimpact", Item::webLandingImpact); });
    });
    group(3, 0, "Стены", [&] {
        settingOption(Item::handClimb, "Лазание руками по стене (эксперимент)",
               "На стене при неподвижном левом стике сожмите грипс у стены, чтобы держаться, и тяните, чтобы лезть; оба грипса прокручивают обзор вдоль неё.",
               S(42), [&] { tabToggle("##handclimb", Item::handClimb); });
        settingOption(Item::joystickRunCamera, "Камера бега по стене от стика",
               "Вкл.: бег от стика поворачивает обзор на стену, как раньше. Выкл.: левый стик управляет обзором и походкой бега по стене по инерции.",
               S(42), [&] { tabToggle("##joystickruncamera", Item::joystickRunCamera); });
        settingOption(Item::wallRunCameraTilt, "Наклон камеры бега по стене", "Мягко наклоняться с телом при беге по стене по горизонтали.", S(42),
               [&] { tabToggle("##wallruncameratilt", Item::wallRunCameraTilt); });
    });
    group(3, 1, "Бой", [&] {
        settingOption(Item::combatResponsive, "Отзывчивость в бою (эксперимент)",
               "В бою игра двигает вас на каждый удар и уклонение: бег Spidy и перенос с приземления не начинаются и не продолжаются, родной бег не держит RT, а A — сразу прыжок игры. Выкл.: как раньше.",
               S(42), [&] { tabToggle("##combatresponsive", Item::combatResponsive); });
        settingOption(Item::combatVisuals, "Визуал боя",
               "Показывать эффекты боя и направленные атаки. Выкл. также разрешает свободные апперкоты и удары сверху; Паучье чутьё остаётся.",
               S(42), [&] { tabToggle("##combatvisuals", Item::combatVisuals); });
        settingOption(Item::halfPunchDamage,
            "Половина урона ударов",
            "Удары и паутинные удары наносят половину урона; подбрасывания, удары сверху и отбрасывание не меняются.",
            S(42), [&] { tabToggle("##halfpunchdamage", Item::halfPunchDamage); });
        settingOption(Item::airFists, "Кулаки в воздухе",
               "Быстро двинутая рука сжимается в кулак, даже если бить некого. Выкл.: только при отмеченном или близком враге, так что в покое руки не сжимаются.",
               S(42), [&] { tabToggle("##airfists", Item::airFists); });
        // The guards (game_guard::setEnemyTypes has the choice from the game's settings, spidy_vr.ini's
        // enemy_types).
        settingOption(Item::enemyTypes, "Типы врагов",
                      "Враги, блокирующие в базовой игре, блокируют ваши удары и паутинные удары, пока их не заплести или не оглушить. Выкл.: никто не защищается, как раньше.",
                      S(42), [&] { tabToggle("##enemytypes", Item::enemyTypes); });
    });
    group(4, 0, "Управление переворотами", [&] {
        settingOption(Item::realisticFlips, "Реалистичные перевороты (эксперимент)",
               "Паутина и взмахи рук крутят вас в воздухе, а приземление ставит на ноги. Пока включено, заменяет повороты «Переворотов», а с ними левый стик рулит.",
               S(42), [&] { tabToggle("##realistic", Item::realisticFlips); });
        settingOption(Item::flips, "Перевороты (эксперимент)",
               "Базовые перевороты правым стиком. С реалистичными переворотами это вместо этого включает руление левым стиком. «Управляемые перевороты» важнее, когда реалистичные выключены.",
               S(42), [&] { changed |= toggle("##flips", &o.flips); });
        settingOption(Item::controlledFlips, "Управляемые перевороты",
               "В воздухе: A включает перевороты левым стиком. Отпускание держит угол. A снова сбрасывает и выходит. Заменяет базовые перевороты; реалистичные сохраняют своё управление.",
               S(42), [&] { tabToggle("##controlledflips", Item::controlledFlips); });
        settingOption(Item::flipSpeed, "Скорость переворота", "Как быстро стик руления крутит вас при полном отклонении.", S(150), [&] {
            stepCombo("##flipspeed", kFlipSpeeds, kFlipSpeedValues, static_cast<int>(std::size(kFlipSpeedValues)),
                      &o.flipSpeed);
        });
    });
    group(4, 1, "Настройка инерции", [&] {
        settingOption(Item::automaticStrength, "Сила вращения",
                   "На паутине: насколько сильно тело поворачивается к её тяге. Куда смотреть — ваше дело.", S(150),
                   [&] { tabCombo("##strength", Item::automaticStrength); });
        settingOption(Item::automaticSpeed, "Макс. скорость вращения", "Быстрейшее вращение, в том числе после отпускания.", S(150),
                   [&] { tabCombo("##maxspeed", Item::automaticSpeed); });
        settingOption(Item::automaticReleaseFlip, "Инерция раскачки", "Отпускание последней паутины сохраняет вращение раскачки.", S(42),
                   [&] { tabToggle("##momentum", Item::automaticReleaseFlip); });
        settingOption(Item::automaticHandStrength, "Инерция рук",
                   "Насколько взмахи рук в воздухе вращают вас; взмахните назад, чтобы замедлиться.", S(150),
                   [&] { tabCombo("##handmomentum", Item::automaticHandStrength); });
        settingOption(Item::automaticAirBrake, "Тормоз вращения в воздухе", "A в воздухе останавливает вращение и ставит на ноги.", S(42),
                   [&] { tabToggle("##brake", Item::automaticAirBrake); });
        settingOption(Item::automaticCombat, "Перевороты в бою",
                   "Выкл.: пока враги рядом и 3 с после, руки и паутина перестают вращать вас, и вы выпрямляетесь.",
                   S(42), [&] { tabToggle("##combat", Item::automaticCombat); });
    });
    group(4, 1, "Тонкая настройка вращения", [&] {
        if (ImGui::CollapsingHeader("Показать тонкую настройку")) {
            settingOption(Item::automaticMinimumSpeed, "Мин. скорость полёта", "Паутина вращает вас, только пока вы летите быстрее этого.", S(150),
                   [&] { tabCombo("##flightspeed", Item::automaticMinimumSpeed); });
            settingOption(Item::automaticResponse, "Отклик вращения", "Как быстро поворот набирает скорость и замедляется. Дольше — мягче.",
                   S(150), [&] { tabCombo("##response", Item::automaticResponse); });
            settingOption(Item::automaticFalloff, "Угловое сопротивление", "Как быстро вращение затухает без новых паутин и взмахов.", S(150),
                   [&] { tabCombo("##drag", Item::automaticFalloff); });
            settingOption(Item::automaticHandThreshold, "Мин. скорость рук", "Взмахи рук медленнее этого не вращают вас.", S(150),
                   [&] { tabCombo("##handspeed", Item::automaticHandThreshold); });
        }
    });
    group(4, 0, "Движение камеры", [&] {
        settingOption(Item::dodgeTumble,
            "Кувырок уклонения (эксперимент)",
            "Когда игра берёт ваше уклонение, обзор наклоняется (НАКЛОН, 24 градуса, меньше полсекунды) или делает полный оборот (ОБОРОТ, 0,6 с) в сторону уклонения; вперёд или назад — только наклон. HUD и руки остаются на месте. Выкл.: обзор ровный, как раньше.",
            S(150), [&] { tabCombo("##dodgetumble", Item::dodgeTumble); });
        settingOption(Item::flipReprojection, "Репроекция переворотов (эксперимент)",
               "Картинка шлема, повёрнутая вашим переворотом, вращением или плавным поворотом с момента отрисовки игрой, как и для головы: повороты плавнее. Выкл.: как раньше, для сравнения.",
               S(42), [&] { tabToggle("##flipreprojection", Item::flipReprojection); });
    });
    group(5, 0, "Контроллеры", [&] {
        settingOption(Item::haptics, "Вибрация контроллеров", "Насколько сильно жужжат паутина и удары.", S(150), [&] {
            stepCombo("##haptics", kHaptics, kHapticValues, static_cast<int>(std::size(kHapticValues)), &o.haptics);
        });
        settingOption(Item::reelHaptics, "Тактильная подмотка", "Подмотка паутины постукивает в этой руке, как лебёдка.", S(42),
               [&] { tabToggle("##reelhaptics", Item::reelHaptics); });
        settingOption(Item::swingHaptics, "Тактильная раскачка", "Раскачка на натянутой паутине мягко постукивает в этой руке, быстрее с ростом скорости.",
               S(42), [&] { tabToggle("##swinghaptics", Item::swingHaptics); });
    });
    group(5, 1, "Тактильный костюм", [&] {
        settingOption(Item::bodyHaptics, "Тактильный костюм", "Жилет, нарукавники и визор bHaptics чувствуют паутину, удары, ветер и Паучье чутьё; должен быть запущен bHaptics Player.",
               S(150), [&] {
                   stepCombo("##bodyhaptics", kHaptics, kHapticValues, static_cast<int>(std::size(kHapticValues)),
                             &o.bodyHaptics);
               });
        settingOption(Item::hapticWebs, "Тактильная паутина", "Выстрелы, удержания, тяга раскачки, рывки и захваты.", S(42),
                   [&] { tabToggle("##hapticwebs", Item::hapticWebs); });
        settingOption(Item::hapticWind, "Тактильный ветер", "Ветер, когда вы летите или падаете без паутины и стен.", S(42),
                   [&] { tabToggle("##hapticwind", Item::hapticWind); });
        settingOption(Item::hapticCombat, "Тактильный бой", "Удары, попадания, Паучье чутьё, уклонения, лечение и замедление.", S(42),
                   [&] { tabToggle("##hapticcombat", Item::hapticCombat); });
        settingOption(Item::hapticMovement, "Тактильное движение", "Приземления, стены, лазание и заряженные прыжки.", S(42),
                   [&] { tabToggle("##hapticmovement", Item::hapticMovement); });
    });
    group(5, 0, "Звук и музыка", [&] {
        settingOption(Item::blowSounds, "Звуки ударов",
               "Выберите звуки ударов игры, тона Spidy или тишину.", S(150),
               [&] { tabCombo("##blowsounds", Item::blowSounds); });
        settingOption(Item::pcMedia, "Медиа ПК",
               "МУЗЫКА телефона играет то же, что ПК: Spotify, браузер. Выкл.: папка Music.", S(42),
               [&] { tabToggle("##pcmedia", Item::pcMedia); });
    });
    group(6, 0, "Картинка", [&] {
        // Percent of the headset's own size, so no choice looks sharper than it is; with the headset checked,
        // the pixels it makes.
        std::string resolutionHelp = "Своё у шлема, на каждую сторону. Выше — чётче; ниже — быстрее.";
        if (const auto eye = headset_.eye()) {
            const auto rendered = eyeSize();
            resolutionHelp = format("%u x %u на глаз; шлем просит %u x %u. Выше — чётче; ниже — быстрее.",
                                    rendered[0], rendered[1], (*eye)[0], (*eye)[1]);
        }
        if (o.renderScale > 100)
            resolutionHelp += " Тратит частоту кадров и память.";
        settingOption(Item::none, "Разрешение рендера", resolutionHelp.c_str(), S(150), [&] {
            ImGui::PushFont(fonts_.semibold, 14);
            if (slider("##resolution", &o.renderScale, static_cast<int>(spidy::minimumRenderScale),
                       static_cast<int>(spidy::maximumRenderScale), "%d%%")) {
                o.renderScale = (o.renderScale + 2) / 5 * 5;
                changed = true;
            }
            ImGui::PopFont();
        });
    });
    group(6, 0, "Качество изображения", [&] {
        // What the scene is rendered at before the game's anti-aliasing brings it to the eye's size; with the
        // headset checked, in pixels.
        std::string upscaleHelp = "Сцена рендерится меньше и растягивается до размера глаза со сглаживанием. Ниже — быстрее и мягче.";
        if (headset_.eye()) {
            const auto rendered = eyeSize();
            const auto scene = spidy::eyeRenderSize(rendered[0], rendered[1], static_cast<uint32_t>(o.upscale));
            upscaleHelp = o.upscale >= 100
                              ? format("Сцена рендерится в %u x %u глаза со сглаживанием. Ниже — быстрее.",
                                       rendered[0], rendered[1])
                              : format("Сцена рендерится в %u x %u и растягивается до %u x %u со сглаживанием. Ниже — быстрее и мягче.",
                                       scene[0], scene[1], rendered[0], rendered[1]);
        }
        settingOption(Item::none, "Масштабирование", upscaleHelp.c_str(), S(150), [&] {
            stepCombo("##upscale", kUpscales, kUpscaleValues, static_cast<int>(std::size(kUpscaleValues)), &o.upscale);
        });
        settingOption(Item::none, "Глубина резкости игры",
               "Выкл.: VR отключает глубину резкости игры, пока работает (её размытие не там, куда вы смотрите). Вкл.: настройка игры сохраняется.",
               S(42), [&] { changed |= toggle("##dof", &o.gameDepthOfField); });
        settingOption(Item::none, "Резкость игры",
               "Выкл.: VR ставит резкость игры на минимум, пока работает. Вкл.: настройка игры сохраняется.", S(42),
               [&] { changed |= toggle("##sharpen", &o.gameSharpening); });
        settingOption(Item::nearClip, "Ближняя отсечка",
               "Как близко к глазам ещё видны предметы. Ближе — руки перед лицом остаются видимыми.", S(150),
               [&] { tabCombo("##nearclip", Item::nearClip); });
    });
    group(6, 1, "Экран игры и кат-сцены", [&] {
        settingOption(Item::screenSize, "Размер экрана игры", "Экран шлема для меню, кат-сцен и плоского режима.", S(150), [&] {
            static constexpr int sizes[] = {0, 1, 2};
            stepCombo("##screen", kScreenSizes, sizes, 3, &o.screenSize);
        });
        settingOption(Item::screenDepth, "Экран игры 3D",
               "Кат-сцены на этом экране объёмны; выше — сцена ближе. Выкл. — плоские.", S(150), [&] {
                   static constexpr int depths[] = {0, 1, 2, 3};
                   stepCombo("##depth", kScreenDepths, depths, 4, &o.screenDepth);
               });
        settingOption(Item::none, "Кат-сцены от первого лица (эксперимент)",
               "Кат-сцены, добивания и погони на машинах идут вокруг вас, изнутри головы персонажа. Нажмите правый стик в сцене, чтобы переключиться на экран-театр и обратно. X на левом контроллере меняет Питера, MJ и Майлза, когда они есть (в том числе если вы на неверной модели Spider-Man). Возможны ошибки.",
               S(42), [&] { changed |= toggle("##fpscenes", &o.firstPersonCutscenes); });
        settingOption(Item::none, "Отслеживание головы в кат-сценах",
                   "Требует кат-сцены от первого лица. Вкл.: голова осматривается; выкл.: камера сцены целится, а правый стик её вращает: лучше при укачивании.",
                   S(42), [&] { ImGui::BeginDisabled(!o.firstPersonCutscenes);
                       changed |= toggle("##fpscenehead", &o.cutsceneHeadTracking);
                       ImGui::EndDisabled(); });
        settingOption(Item::none, "Полностью отключить экран-театр",
               "Каждая сцена идёт вокруг вас в VR, никогда на экране-театре: от камеры сцены или от первого лица при включённых кат-сценах от первого лица (тогда правый стик переключает между ними).",
               S(42), [&] { changed |= toggle("##notheater", &o.disableTheater); });
    });
    group(6, 1, "HUD и стиль", [&] {
        settingOption(Item::hud, "HUD", "Насколько крупно HUD игры показывается перед вами; выкл. — в VR его нет.", S(150), [&] {
            static constexpr int sizes[] = {0, 1, 2, 3};
            stepCombo("##hud", kHudSizes, sizes, 4, &o.hud);
        });
        settingOption(Item::steadyHud, "Стабильный HUD (эксперимент)",
               "HUD показывает сам шлем со своей частотой, а не рисуется в картинке игры: он стоит на месте, когда игра отстаёт. Выкл.: как раньше, для сравнения.",
               S(42), [&] { tabToggle("##steadyhud", Item::steadyHud); });
        settingOption(Item::uiStyle, "Стиль интерфейса",
               "Свои метки Spidy, колесо гаджетов и шкалы: «Комикс», как в роликах Spidy, или «Тех», как HUD игры.",
               S(150), [&] { tabCombo("##uistyle", Item::uiStyle); });
    });
    group(6, 0, "Монитор и запись", [&] {
        settingOption(Item::none, "Маленькое окно игры", "Экономит время GPU, пока вы играете в VR.", S(42),
               [&] { changed |= toggle("##small", &o.smallWindow); });
        settingOption(Item::none, "Частота кадров монитора",
               "Как часто монитор получает левый глаз в VR. Каждая картинка отнимает у видеокарты время, нужное шлему.",
               S(150), [&] {
                   stepCombo("##monitor", kMonitorRates, kMonitorRateValues,
                             static_cast<int>(std::size(kMonitorRateValues)), &o.monitorRate);
               });
        settingOption(Item::recordingFov, "Поле зрения записи",
               "Отдельный вид на мониторе для записи, такой ширины, вместо левого глаза. Тратит частоту кадров; метки Spidy остаются в шлеме.",
               S(150), [&] { tabCombo("##recordingfov", Item::recordingFov); });
        settingOption(Item::recordingSmoothing, "Сглаживание записи",
               "Насколько мягко вид записи поворачивается за головой; вид шлема не сглаживается никогда.",
               S(150), [&] { tabCombo("##recordingsmoothing", Item::recordingSmoothing); });
    });
    group(8, 0, "Устранение неполадок", [&] {
        settingOption(Item::none, "Обычная камера на мониторе",
               "Только для ошибки драйвера дисплея при запуске VR: игра сохраняет свою камеру, и монитор показывает её. Тратит частоту кадров; тени и дальние детали следуют за этой камерой, а «Поле зрения записи» ничего не делает.",
               S(42), [&] { changed |= toggle("##stock", &o.stockMonitorView); });
        settingOption(Item::runLogs, "Журналы запуска",
               "Пишет, как вы бежите, приземляетесь, прыгаете и скачете, частоту кадров и докуда дошёл VR, в консоль (строки diag) и файл -diag.log рядом с отчётом о сессии, для отправки. Выкл. — ничего не пишется. На игру не влияет.",
               S(42), [&] { tabToggle("##runlogs", Item::runLogs); });
    });
    ImGui::EndDisabled();
    if (changed)
        save();
    if (tabChanged && !saveTabOnly(tabOnly_))
        profileStatus("Spidy не удалось сохранить эту настройку в %APPDATA%\\Spidy\\spidy_vr.ini.", true);
    ImGui::SetCursorScreenPos(ImVec2(base.x, std::max(columnY[0], columnY[1]) - gap));
    ImGui::Dummy(ImVec2(width, S(6)));
    ImGui::EndChild();
    ImGui::PopID();
}

// --- Profiles ----------------------------------------------------------------------

void App::refreshProfiles() {
    profiles_.clear();
    for (const auto& preset : spidy::launcher::builtInProfiles())
        profiles_.push_back({preset.profile.name, preset.profile, true});
    const auto saved = savedProfiles();
    profiles_.insert(profiles_.end(), saved.begin(), saved.end());
    tabOnly_ = loadTabOnly();
    profilesStale_ = false;
}

App::ProfileState App::profileState() {
    namespace text = spidy::launcher;
    if (profilesStale_)
        refreshProfiles();
    const text::PlaySettings now = playSettings();
    // The profile these settings are: the one last used or saved while they still are its, else the first
    // that holds them all.
    ProfileState state;
    for (const auto& saved : profiles_)
        if (saved.selectionKey() == settings_.profile)
            state.remembered = &saved;
    if (state.remembered && text::profileMatches(state.remembered->profile, now))
        state.current = state.remembered;
    for (const auto& saved : profiles_)
        if (!state.current && (saved.builtIn || saved.profile.complete()) &&
            text::profileMatches(saved.profile, now))
            state.current = &saved;
    state.changed = !state.current && state.remembered;
    return state;
}

void App::profileStatus(std::string message, bool warning) {
    profileStatus_ = std::move(message);
    profileWarning_ = warning;
    profileStatusUntil_ = ImGui::GetTime() + 10;
}

bool App::keepProfile(const Profile& profile) {
    profilesStale_ = true;
    if (saveProfile(profile.name, spidy::launcher::profileText(profile, kVersion)))
        return true;
    profileStatus("Spidy не удалось сохранить профиль в " + narrow(profilesFolder()) + ".", true);
    return false;
}

void App::useProfile(const Profile& profile, const std::string& name, bool builtIn) {
    if (session_.running())
        return;
    namespace text = spidy::launcher;
    text::PlaySettings settings = playSettings();
    // Previous settings themselves: back to what was used before, and what is used now takes their place,
    // to switch back with.
    const bool previous = name == kPreviousProfile;
    std::string message = previous ? "Возврат к предыдущим настройкам." : "Использую " + name + ".";
    const bool held = std::any_of(profiles_.begin(), profiles_.end(), [&](const SavedProfile& saved) {
        return saved.profile.complete() && text::profileMatches(saved.profile, settings);
    });
    if (!held && !text::profileMatches(profile, settings)) {
        if (!keepProfile(text::profileOf(settings, kPreviousProfile)))
            return;
        message += previous ? " То, что было, теперь «Предыдущие настройки»."
                            : std::string(" То, что было, сохранено как ") + kPreviousProfile + ".";
    }
    text::applyProfile(profile, settings);
    if (!(settings.tab == tabOnly_)) {
        if (!saveTabOnly(settings.tab)) {
            profileStatus("Spidy не удалось сохранить собственные настройки раздела СЕТАП SPIDY VR для " + name + ".", true);
            return;
        }
        tabOnly_ = settings.tab;
    }
    settings_.options = settings.options;
    // Previous settings are no profile to save changes to.
    settings_.profile = previous ? std::string() : builtIn ? text::builtInProfileKey(name) : name;
    save();
    profileStatus(message);
}

void App::openImport(std::string_view text, const std::string& fallbackName, const std::string& source) {
    auto profile = spidy::launcher::readProfile(text);
    tab_ = Tab::options;
    optionPage_ = static_cast<int>(spidy::vr_settings::categoryCount);
    if (!profile) {
        profileStatus(source + " не содержит профиль Spidy.", true);
        return;
    }
    // Shared while it was kept as the settings before another profile: the next profile used would
    // replace it.
    std::string name = spidy::launcher::profileName(profile->name.empty() ? fallbackName : profile->name);
    if (spidy::launcher::profileFileName(name).empty() || _stricmp(name.c_str(), kPreviousProfile) == 0)
        name = "Общий профиль";
    std::snprintf(profileName_.data(), profileName_.size(), "%s", name.c_str());
    importing_ = std::move(profile);
    wantImport_ = true;
}

void App::importFile(const std::wstring& path) {
    const std::filesystem::path file(path);
    openImport(readTextFile(path), narrow(file.stem().wstring()), narrow(file.filename().wstring()));
}

std::optional<SavedProfile> App::profileChoices(const ProfileState& state) {
    namespace text = spidy::launcher;
    if (ImGui::IsWindowAppearing())
        profilesStale_ = true;
    std::optional<SavedProfile> chosen;
    const auto now = playSettings();
    bool builtIns = true;
    ImGui::SeparatorText("Игровые пресеты");
    for (const auto& saved : profiles_) {
        if (builtIns && !saved.builtIn) {
            ImGui::SeparatorText("Ваши профили");
            builtIns = false;
        }
        ImGui::PushID(saved.selectionKey().c_str());
        if (ImGui::Selectable(saved.name.c_str(), &saved == state.current))
            chosen = saved;
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
            std::string lines;
            if (saved.builtIn)
                lines = std::string(text::builtInProfileDescription(saved.name)) +
                        "\nЛичная настройка сохраняется.\n\n";
            const auto changes = text::profileChanges(saved.profile, now);
            lines += changes.empty() ? "Эти настройки активны." : "Их применение меняет:";
            for (size_t i = 0; i < changes.size() && i < 12; ++i)
                lines += "\n" + changes[i].setting + "   " + changes[i].from + " -> " + changes[i].to;
            if (changes.size() > 12)
                lines += format("\nи ещё %d.", static_cast<int>(changes.size() - 12));
            tip(lines.c_str());
        }
        if (saved.builtIn) {
            ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
            ImGui::TextWrapped("%s", text::builtInProfileDescription(saved.name));
            ImGui::PopStyleColor();
        }
        ImGui::PopID();
    }
    return chosen;
}

void App::playProfile(float width, bool running) {
    const ProfileState state = profileState();
    const SavedProfile* active = state.current ? state.current : state.remembered;
    const std::string name = active ? active->name + (state.changed ? "*" : "") : "Свои";
    ImGui::PushFont(fonts_.semibold, 15);
    ImGui::TextUnformatted("Профиль");
    ImGui::SameLine();
    if (link("Управление")) {
        tab_ = Tab::options;
        optionPage_ = static_cast<int>(spidy::vr_settings::categoryCount);
    }
    ImGui::SetNextItemWidth(width);
    ImGui::SetNextWindowSizeConstraints(ImVec2(S(420), 0), ImVec2(S(560), S(450)));
    std::optional<SavedProfile> chosen;
    ImGui::BeginDisabled(running);
    if (ImGui::BeginCombo("##playProfile", name.c_str(), ImGuiComboFlags_HeightLargest)) {
        chosen = profileChoices(state);
        ImGui::EndCombo();
    }
    ImGui::EndDisabled();
    if (running && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        tip("Остановите VR, чтобы сменить профиль для следующей сессии.");
    ImGui::PopFont();
    const bool status = ImGui::GetTime() < profileStatusUntil_;
    const char* help = running ? "Остановите VR для смены профиля."
                       : status ? profileStatus_.c_str()
                       : state.changed ? "Параметры изменены. Профили сохранят их копию."
                       : active && active->builtIn ? "Игровой пресет. Ваша личная настройка сохраняется."
                                                  : "Выберите пресет или один из сохранённых профилей.";
    ImGui::PushFont(fonts_.body, 12);
    ImGui::PushStyleColor(ImGuiCol_Text, vec(status && profileWarning_ ? kYellow : kPaperDim));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextUnformatted(help);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::PopFont();
    if (chosen)
        useProfile(chosen->profile, chosen->name, chosen->builtIn);
}

void App::profileCard(float width) {
    namespace text = spidy::launcher;
    const ProfileState state = profileState();
    const SavedProfile* current = state.current;
    const SavedProfile* remembered = state.remembered;
    const bool changed = state.changed;
    const text::PlaySettings now = playSettings();
    const bool status = ImGui::GetTime() < profileStatusUntil_;
    const std::string help =
        status    ? profileStatus_
        : changed && remembered->builtIn ? "Пресет изменён. Сохраните как профиль, чтобы оставить свою версию."
        : changed ? "Изменено с момента использования " + remembered->name + ". «Сохранить изменения» оставит их в нём."
                  : std::string("Сохраняйте, переключайте и делитесь наборами этих параметров: скопируйте свой в сообщение Discord, вставьте чужой или бросьте файл .spidy на это окно.");
    const std::string preview = current   ? current->name
                                : changed ? remembered->name + "*"
                                          : std::string("Нет");
    enum class Action { none, use, saveChanges, saveAs, copy, exportFile, paste, importFile, remove, folder };
    Action action = Action::none;
    std::optional<SavedProfile> chosen;
    const auto section = [&](const char* name) {
        ImGui::PushFont(fonts_.kicker, 12.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
        ImGui::SeparatorText(upper(name).c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();
    };
    if (beginCard("##profile", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY)) {
        const float resetWidth = S(170);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), 0));
        cardTitle("Профиль", resetWidth);
        if (button("Сбросить все параметры", resetWidth)) {
            // Your body's measurements are not options: they stay.
            auto& o = settings_.options;
            const SessionOptions kept = o;
            o = SessionOptions{};
            o.eyeHeightMm = kept.eyeHeightMm;
            o.armLengthMm = kept.armLengthMm;
            o.calibrationPrompt = kept.calibrationPrompt;
            o.firstSetup = kept.firstSetup;
            save();
            // And those spidy_vr.ini keeps.
            if (!(tabOnly_ == spidy::vr_settings::Values{})) {
                if (saveTabOnly({}))
                    tabOnly_ = {};
                else
                    profileStatus("Spidy не удалось сбросить настройки в %APPDATA%\\Spidy\\spidy_vr.ini.",
                                  true);
            }
        }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
            tip("Все параметры здесь обратно к значениям Spidy; калибровка тела сохраняется.");
        ImGui::Dummy(ImVec2(0, S(10)));
        ImGui::PopStyleVar();
        ImGui::SetNextItemWidth(S(280));
        ImGui::SetNextWindowSizeConstraints(ImVec2(S(420), 0), ImVec2(S(560), S(650)));
        ImGui::PushFont(fonts_.semibold, 15);
        if (ImGui::BeginCombo("##profile", preview.c_str(), ImGuiComboFlags_HeightLargest)) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), S(7)));
            chosen = profileChoices(state);
            if (chosen)
                action = Action::use;
            section("Сохранить эти настройки");
            if (changed && !remembered->builtIn &&
                ImGui::Selectable(("Сохранить изменения в " + remembered->name).c_str()))
                action = Action::saveChanges;
            if (ImGui::Selectable("Сохранить как профиль..."))
                action = Action::saveAs;
            section("Поделиться своим");
            if (ImGui::Selectable("Копировать для отправки"))
                action = Action::copy;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                tip("Копирует эти параметры текстом: вставьте, скажем, в сообщение Discord.");
            if (ImGui::Selectable("Экспорт в файл..."))
                action = Action::exportFile;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                tip("Сохраняет эти параметры в файл .spidy для отправки.");
            section("Использовать чужой");
            if (ImGui::Selectable("Вставить профиль"))
                action = Action::paste;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                tip("Например, скопированный из сообщения Discord. Вы увидите, что он меняет, до применения.");
            if (ImGui::Selectable("Импорт из файла..."))
                action = Action::importFile;
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
                tip("Файл .spidy. Его также можно перетащить в это окно.");
            ImGui::Separator();
            if (ImGui::BeginMenu("Удалить профиль", std::any_of(profiles_.begin(), profiles_.end(),
                                [](const SavedProfile& saved) { return !saved.builtIn; }))) {
                for (const auto& saved : profiles_)
                    if (!saved.builtIn && ImGui::MenuItem(saved.name.c_str())) {
                        action = Action::remove;
                        chosen = saved;
                    }
                ImGui::EndMenu();
            }
            if (ImGui::Selectable("Открыть папку профилей"))
                action = Action::folder;
            ImGui::PopStyleVar();
            ImGui::EndCombo();
        }
        ImGui::PopFont();
        ImGui::SameLine(0, S(18));
        ImGui::BeginGroup();
        ImGui::PushStyleColor(ImGuiCol_Text, vec(status && profileWarning_ ? kYellow : kPaperDim));
        ImGui::PushTextWrapPos(0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(help.c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, S(2)));
    }
    endCard();
    // Shared under the name of the profile they are, else none: whoever imports them names them.
    const std::string name = current ? current->name : std::string();
    const Profile sharing = current && current->builtIn ? current->profile : text::profileOf(now, name);
    switch (action) {
    case Action::none: break;
    case Action::use: useProfile(chosen->profile, chosen->name, chosen->builtIn); break;
    case Action::saveChanges:
        if (keepProfile(text::profileOf(now, remembered->name)))
            profileStatus("Сохранено " + remembered->name + ".");
        break;
    case Action::saveAs: {
        const auto* base = current ? current : remembered;
        const std::string suggested = base ? base->name + (base->builtIn ? " своё" : "") : "Мои настройки";
        std::snprintf(profileName_.data(), profileName_.size(), "%s", suggested.c_str());
        wantSaveProfile_ = true;
        break;
    }
    case Action::copy:
        ImGui::SetClipboardText(text::profileMessage(sharing, kVersion).c_str());
        profileStatus("Скопировано. Вставьте в сообщение Discord; другие примут это через «Вставить профиль».");
        break;
    case Action::exportFile: {
        const std::string file = text::profileFileName(name.empty() ? "Мои настройки Spidy" : name);
        if (const auto path = browseProfileDestination(window_, widen(file) + L".spidy")) {
            Profile exported = sharing;
            exported.name = name.empty() ? file : name;
            if (writeTextFile(*path, text::profileText(exported, kVersion)))
                profileStatus("Экспортировано " + narrow(std::filesystem::path(*path).filename().wstring()) + ".");
            else
                profileStatus("Spidy не удалось записать " + narrow(*path) + ".", true);
        }
        break;
    }
    case Action::paste: {
        const char* clipboard = ImGui::GetClipboardText();
        openImport(clipboard ? clipboard : "", "", "Буфер обмена");
        break;
    }
    case Action::importFile:
        if (const auto path = browseForProfile(window_))
            importFile(*path);
        break;
    case Action::remove:
        if (deleteProfile(chosen->name)) {
            if (settings_.profile == chosen->name) {
                settings_.profile.clear();
                save();
            }
            profileStatus("Удалено " + chosen->name + ": оно в Корзине.");
        } else {
            profileStatus("Spidy не удалось удалить " + chosen->name + ".", true);
        }
        profilesStale_ = true;
        break;
    case Action::folder: openPath(profilesFolder()); break;
    }
}

void App::profileModals() {
    namespace text = spidy::launcher;
    if (wantSaveProfile_) {
        ImGui::OpenPopup("Сохранить как профиль");
        wantSaveProfile_ = false;
    }
    if (wantImport_) {
        ImGui::OpenPopup("Импорт профиля");
        wantImport_ = false;
    }
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize;
    const auto heading = [&](const char* title, const std::string& message) {
        misprint(ImGui::GetWindowDrawList(), fonts_.display, S(30), ImGui::GetCursorScreenPos(), col(kPaper),
                 upper(title).c_str());
        ImGui::Dummy(ImVec2(0, S(32)));
        ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
        ImGui::TextWrapped("%s", message.c_str());
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, S(6)));
    };
    // The name the profile is saved under (its file's), and whether Enter was pressed in it.
    const auto nameField = [&]() -> std::pair<std::string, bool> {
        if (ImGui::IsWindowAppearing())
            ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::PushFont(fonts_.semibold, 15);
        const bool enter =
            ImGui::InputTextWithHint("##name", "Его имя", profileName_.data(), profileName_.size(),
                                     ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopFont();
        const std::string file = text::profileFileName(profileName_.data());
        if (!file.empty() && profileExists(file)) {
            ImGui::PushStyleColor(ImGuiCol_Text, vec(kYellow));
            ImGui::TextWrapped("У вас есть профиль с таким именем: сохранение заменит его.");
            ImGui::PopStyleColor();
        }
        ImGui::Dummy(ImVec2(0, S(8)));
        return {file, enter};
    };
    const auto primary = [&](const char* label, float width, bool enabled) {
        ImGui::BeginDisabled(!enabled);
        const bool clicked = button(label, width, Ink::primary);
        ImGui::EndDisabled();
        return clicked;
    };

    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(S(480), 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(24), S(22)));
    if (ImGui::BeginPopupModal("Сохранить как профиль", nullptr, flags)) {
        heading("Сохранить как профиль",
                "Эти параметры под именем: настройки раздела СЕТАП SPIDY VR, его собственные тоже, и бег по стенам. Ваши параметры графики и калибровка тела в него не входят.");
        const auto [file, enter] = nameField();
        const float width = (ImGui::GetContentRegionAvail().x - S(12)) * 0.5f;
        const bool saving = primary("Сохранить", width, !file.empty()) || (enter && !file.empty());
        ImGui::SameLine(0, S(12));
        if (saving) {
            if (keepProfile(text::profileOf(playSettings(), file))) {
                settings_.profile = file;
                save();
                profileStatus("Сохранено " + file + ".");
            }
            ImGui::CloseCurrentPopup();
        } else if (button("Отмена", width) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();

    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(S(580), 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(24), S(22)));
    if (ImGui::BeginPopupModal("Импорт профиля", nullptr, flags)) {
        bool done = !importing_;
        if (importing_) {
            const Profile& profile = *importing_;
            heading("Импорт профиля", profile.madeWith.empty()
                                            ? std::string("Профиль настроек Spidy. Назовите его, затем сохраните.")
                                            : "Профиль настроек Spidy, сохранённый Spidy " + profile.madeWith +
                                                  ". Назовите его, затем сохраните.");
            const auto [file, enter] = nameField();
            const auto changes = text::profileChanges(profile, playSettings());
            std::string summary = "Ваши параметры уже совпадают с его настройками.";
            if (changes.size() == 1)
                summary = "Его применение меняет один из ваших параметров:";
            else if (changes.size() > 1)
                summary = format("Его применение меняет %d ваших параметров:", static_cast<int>(changes.size()));
            ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
            ImGui::TextUnformatted(summary.c_str());
            ImGui::PopStyleColor();
            if (!changes.empty()) {
                const float line = ImGui::GetTextLineHeightWithSpacing();
                const float height = std::min(static_cast<float>(changes.size()), 10.f) * line + S(18);
                ImGui::PushStyleColor(ImGuiCol_ChildBg, vec(kWell));
                ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(12), S(9)));
                ImGui::BeginChild("##changes", ImVec2(0, height),
                                  ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_Borders);
                for (const auto& change : changes) {
                    ImGui::PushFont(fonts_.semibold, 14);
                    ImGui::TextUnformatted(change.setting.c_str());
                    ImGui::PopFont();
                    ImGui::SameLine(S(220));
                    ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
                    ImGui::TextUnformatted((change.from + "  \xE2\x86\x92").c_str());
                    ImGui::PopStyleColor();
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Text, vec(kYellow));
                    ImGui::TextUnformatted(change.to.c_str());
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor();
            }
            if (!profile.complete()) {
                ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
                const int held = static_cast<int>(profile.count());
                const int all = static_cast<int>(profile.values.size());
                ImGui::TextWrapped("В нём %d из %d настроек профиля; остальные остаются как есть.",
                                   held, all);
                ImGui::PopStyleColor();
            }
            ImGui::Dummy(ImVec2(0, S(8)));
            const float width = (ImGui::GetContentRegionAvail().x - S(24)) / 3;
            const bool running = session_.running();
            const bool use = primary("Сохранить и использовать", width, !file.empty() && !running) ||
                             (enter && !file.empty() && !running);
            if (running && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                tip("Сначала остановите VR: сессия хранит параметры, с которыми началась.");
            ImGui::SameLine(0, S(12));
            ImGui::BeginDisabled(file.empty());
            const bool keep = button("Только сохранить", width);
            ImGui::EndDisabled();
            ImGui::SameLine(0, S(12));
            const bool cancel = button("Отмена", width) || ImGui::IsKeyPressed(ImGuiKey_Escape);
            Profile named = profile;
            named.name = file;
            if (use && keepProfile(named))
                useProfile(named, file);
            else if (keep && keepProfile(named))
                profileStatus("Сохранено " + file + ": теперь он в ваших профилях.");
            done = use || keep || cancel;
        }
        if (done) {
            importing_.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

void App::controls(ImVec2 origin, ImVec2 size) {
    struct Entry {
        const char* control;
        const char* action;
    };
    struct Group {
        const char* title;
        std::vector<Entry> entries;
    };
    const Group groups[] = {
        {"РАСКАЧКА",
         {{"Сожмите грипс", "Паутина этой руки летит по контроллеру; держите для раскачки"},
          {"Отпустите грипс", "Отпустить"},
          {"Курок", "Подматывать, пока паутина прикреплена"},
          {"Резко дёрните руку", "Рвануть к якорю паутины"},
          {"Потяните руку к себе", "Паутина — верёвка в вашей руке: вы летите туда, куда тянете"},
          {"Вторая рука на паутине, грипс", "Она хватает ту же паутину. Верхняя рука несёт вас: тяните ею или лезьте поочерёдно"},
          {"Угол на пути", "Паутина огибает его и держит; качнитесь назад — она снова натянется"}}},
        {"ЗАХВАТ",
         {{"Грипс на предмет или бандита", "Поймайте его паутиной"},
          {"Курок", "Подмотайте его"},
          {"Резко дёрните руку", "Рваните его к руке"},
          {"Отпустите грипс", "Бросьте: чем сильнее взмах, тем быстрее полёт"}}},
        {"БОЙ",
         {{"Ударьте бандита", "Быстрый кулак, встретивший его, наносит удар тем сильнее, чем быстрее двигался. Вы это чувствуете, слышите и видите, а время на миг замирает"},
          {"Ударьте бандита через комнату", "Паутинный удар: вы летите к нему, и удар приходит по прибытии. До 10 м, с земли, с прыжка или с раскачки"},
          {"Ударьте по паутине в бандита, которого она держит", "То же: вы летите к нему. Резкая тяга всё ещё рывком тянет его к вам"},
          {"Апперкот", "Поднимает его в воздух. Бейте вверх вслед за ним: вы висите рядом, пока удары достигают цели"},
          {"Ударьте вниз по бандиту в воздухе", "Вбивает его в землю"},
          {"Удары подряд", "Счёт растёт (X2, X3...): каждый бьёт сильнее, а пятый — добивание, отправляющее его в полёт, если провести его по стрелке"},
          {"Кольцо над бандитом", "Ваш следующий удар идёт в него и ни в кого больше: в того, на кого вы смотрите, до 10 м. Попадёте — кольцо зацепится (четыре деления), пока он не упадёт"},
          {"Сменить цель", "Посмотрите прямо на другого врага треть секунды"},
          {"KO!", "Бандит, выбитый вашим ударом: кольцо свободно, смотрите на следующего"},
          {"Стрелка в кольце", "Названный удар, со второго удара. Он идёт с той стороны, откуда кулак: хук с этой стороны, апперкот снизу или удар сверху, на расстоянии руки или по отмеченному бандиту через комнату. Он бьёт сильнее и бросает его туда; жёлтая стрелка в рваное красное кольцо зовёт добивание"},
          {"Линии Паучьего чутья над бандитом", "Он сейчас ударит, как предупреждает сама игра. Кольцо сходится на ударе; жёлтая вспышка — сейчас. Вне вида его метка показывается у середины обзора, наконечник указывает на него"},
          {"Синие линии: бросьте в него кулак", "Контратака: его атака срывается, он ваша цель, и вы летите к нему, если он вне досягаемости. Удар отправляет его в полёт"},
          {"Красные / жёлтые линии", "Уклонение (B) / прыжок (A): контратака эту атаку не срывает"},
          {"Линии во время раскачки", "Паутина, несущая вас, сама уклоняется от ударов красных и синих линий: уклонение самой игры на ходу, с её Концентрацией"},
          {"Рваните бандита, пока вы в воздухе", "Он летит к вам и зависает перед вами; время замедляется, когда он прилетает, и вы висите там. Ударьте его"},
          {"Замедление само", "Время на миг замедляется при добивании, названном ударе, бандите, прилетевшем к вам в воздухе, и идеальном уклонении"}}},
        {"ДВИЖЕНИЕ",
         {{"Левый стик", "Шаг и бег"},
          {"A", "Прыжок. Удержите на земле, чтобы зарядить прыжок, и отпустите: чем дольше держите, тем выше; с левым стиком — и вперёд"},
          {"B", "Уклонение туда, куда указывает левый стик: B игры"},
          {"Y", "Взаимодействие с тем, на что смотрите: Y игры (рюкзаки, двери, подсказки); паутинный удар в бою, в том числе на раскачке (машина в погоне). Удержите — и вы шагнёте к объекту, пока игра его не возьмёт"},
          {"X там, где игра показывает LB + RB", "LB + RB игры: бросить предмет, дёрнуть дверь или решётку; держите столько, сколько игра хочет держать обе. Её подсказка и маркер показывают X. Предмет летит туда, куда указывает вторая рука"},
          {"Правый стик вниз", "Лечение: D-pad вниз игры. Отклоните до упора вниз и удержите мгновение"},
          {"Правый стик вверх", "LT + RT игры: рывок к точке, вход в вентиляцию, где игра показывает обе; в том числе на раскачке. Нет точки? Держите (время замедляется, пока игра целится), посмотрите на точку и отпустите, чтобы рвануть туда"},
          {"Рука к виску, курок", "Сканируйте окружение: R3 игры"},
          {"Обе руки у груди, оба курка", "Функция костюма игры: её L3 + R3, когда шкала полна"},
          {"Кнопка меню", "Пауза; там ПЕРЕКЛЮЧИТЬСЯ НА ЭКРАН ИГРЫ запускает игру как есть, на 3D-экране, а настройки VR — в «Настройках» > СЕТАП SPIDY VR"},
          {"Оба стика нажаты", "Тоже пауза: под SteamVR кнопка меню Quest открывает панель SteamVR"},
          {"Грипс за бедром, поднимите", "Ваш телефон. МЕНЮ открывает меню игры (карта, костюмы, навыки), КАМЕРА — камеру игры, МУЗЫКА — ваши песни. Стик выбирает, A открывает, B убирает"},
          {"Удержите X", "Колесо гаджетов: ведите руку к гаджету и отпустите, чтобы взять (только эжектор паутины, пока игра не даст другой). Когда игра просит свой X, X — это тот X"},
          {"Кнопка, которую показывает игра", "Нажмите одноимённую: A, B, X и Y как есть, X — её LB + RB, левый курок — её LT или LB, правый курок — её RT или RB, клики стиков — её L3 и R3, отклонение правого стика — её D-pad. Когда она просит X, удар — это тот X"}}},
        {"МЕНЮ И КАТ-СЦЕНЫ",
         {{"Левый стик", "Перемещение по меню (они видны на экране в шлеме)"},
          {"A  /  B", "Выбор  /  Назад"},
          {"Грипсы", "Переключение вкладок меню"},
          {"Кнопка меню  /  оба стика нажаты", "Старт"}}},
        {"КОНТРОЛЛЕРЫ STEAM FRAME",
         {{"A, B, X, Y", "Все четыре на правом контроллере, каждая — одноимённая кнопка выше: прыжок, уклонение, колесо гаджетов, взаимодействие"},
          {"Меню  /  Вид", "Пауза  /  Меню игры, как МЕНЮ телефона"},
          {"D-pad", "Собственный D-pad игры: вниз лечит. Вниз и вверх правого стика работают как выше"},
          {"Бамперы", "Не используются: курки и грипсы — ваша паутина"}}},
    };
    const float gap = S(18);
    float columnY[2] = {origin.y, origin.y};
    ImGui::SetCursorScreenPos(origin);
    ImGui::BeginChild("##controlsScroll", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), 0));
    const ImVec2 base = ImGui::GetCursorScreenPos();
    const float contentWidth = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ScrollbarSize - S(6);
    const float columnWidth = (contentWidth - gap) * 0.5f;
    columnY[0] = columnY[1] = base.y;
    // The README's pictures of them first, one under another, each as many pixels wide as it is drawn (never wider
    // than it is), then each control in words.
    for (const Picture& picture : controlsPictures_) {
        if (!picture.texture || picture.size.x <= 0)
            continue;
        const float width = std::floor(std::min(contentWidth, picture.size.x));
        const float height = std::round(width * picture.size.y / picture.size.x);
        if (const ImTextureID texture = picture.texture(static_cast<int>(width)); texture != ImTextureID_Invalid) {
            auto* draw = ImGui::GetWindowDrawList();
            const ImVec2 min(std::round(base.x), std::round(columnY[0])), max(min.x + width, min.y + height);
            draw->AddImage(ImTextureRef(texture), min, max);
            draw->AddRect(min, max, col(kLine));
            ImGui::SetCursorScreenPos(min);
            ImGui::Dummy(ImVec2(width, height));
            columnY[0] = columnY[1] = max.y + gap;
        }
    }
    for (int g = 0; g < static_cast<int>(std::size(groups)); ++g) {
        const int column = g % 2;
        ImGui::SetCursorScreenPos(ImVec2(base.x + column * (columnWidth + gap), columnY[column]));
        ImGui::PushID(g);
        if (beginCard("##group", ImVec2(columnWidth, 0), ImGuiChildFlags_AutoResizeY)) {
            cardTitle(groups[g].title);
            ImGui::Dummy(ImVec2(0, S(8)));
            auto* draw = ImGui::GetWindowDrawList();
            const float keyWidth = S(180), keySize = S(14.5f), actionSize = S(14.5f);
            for (const auto& entry : groups[g].entries) {
                const ImVec2 at = ImGui::GetCursorScreenPos();
                const float width = ImGui::GetContentRegionAvail().x;
                // The control as a key cap in capitals, what it does beside it.
                const std::string key = upper(entry.control);
                const ImVec2 keyExtent = measure(fonts_.label, keySize, key.c_str(), keyWidth - S(16));
                const ImVec2 actionExtent = measure(fonts_.body, actionSize, entry.action, width - keyWidth - S(14));
                const float height = std::max(keyExtent.y + S(10), actionExtent.y) + S(12);
                const ImVec2 capEnd(at.x + std::min(keyExtent.x + S(16), keyWidth), at.y + keyExtent.y + S(10));
                draw->AddRectFilled(at, capEnd, col(kSurfaceHigh), S(4));
                draw->AddRect(at, capEnd, col(kLine), S(4), 0, S(1));
                draw->AddText(fonts_.label, keySize, ImVec2(at.x + S(8), at.y + S(5)), col(kPaper), key.c_str(), nullptr,
                              keyWidth - S(16));
                draw->AddText(fonts_.body, actionSize, ImVec2(at.x + keyWidth + S(14), at.y + S(4)), col(kLogText),
                              entry.action, nullptr, width - keyWidth - S(14));
                ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + height));
                ImGui::Dummy(ImVec2(width, 0));
            }
        }
        endCard();
        ImGui::PopID();
        columnY[column] = ImGui::GetItemRectMax().y + gap;
    }
    const float tipsY = std::max(columnY[0], columnY[1]);
    ImGui::SetCursorScreenPos(ImVec2(base.x, tipsY));
    if (beginCard("##tips", ImVec2(contentWidth, 0), ImGuiChildFlags_AutoResizeY)) {
        cardTitle("Полезно знать");
        ImGui::Dummy(ImVec2(0, S(4)));
        ImGui::PushStyleColor(ImGuiCol_Text, vec(kLogText));
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted("Запускайте игру из Spidy при закрытой игре: тогда Spidy даёт ей больше памяти рендера, нужной VR. При подключении к уже запущенной игре VR работает, но может рассыпаться.");
        ImGui::Dummy(ImVec2(0, S(10)));
        ImGui::TextUnformatted("Игра встаёт на паузу, пока другое окно впереди на рабочем столе. Если в шлеме неподвижная картинка, щёлкните окно игры один раз.");
        ImGui::Dummy(ImVec2(0, S(10)));
        ImGui::TextUnformatted("Клавиатура не двигает персонажа, как только контроллеры VR нажали кнопку; настоящий геймпад продолжает работать.");
        ImGui::Dummy(ImVec2(0, S(10)));
        ImGui::TextUnformatted("Маркеры прицела, синий для левой руки и оранжевый для правой: кольцо там, где паутина зацепится, бледное пунктирное кольцо — где зацепится в воздухе, красный крест — где промахнётся, и вращающееся кольцо из трёх дуг вокруг предмета или бандита, которого поймает. Маркер сжимается, когда вы жмёте грипс. «МАРКЕРЫ ПРИЦЕЛА» в «Параметрах» > SPIDY VR или в настройках лаунчера скрывают их.");
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, S(4)));
    }
    endCard();
    ImGui::Dummy(ImVec2(0, S(4)));
    ImGui::PopStyleVar();
    ImGui::EndChild();
}

void App::about(ImVec2 origin, ImVec2 size) {
    ImGui::SetCursorScreenPos(origin);
    ImGui::BeginChild("##aboutScroll", size, ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
    const ImVec2 base = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ScrollbarSize - S(6);
    const float gap = S(18);
    const float rightWidth = std::clamp(width * 0.42f, S(360), S(480));
    const float leftWidth = width - gap - rightWidth;
    ImGui::SetCursorScreenPos(base);
    if (beginCard("##about", ImVec2(leftWidth, 0), ImGuiChildFlags_AutoResizeY)) {
        auto* draw = ImGui::GetWindowDrawList();
        const ImVec2 at = ImGui::GetCursorScreenPos();
        badge(draw, ImVec2(at.x + S(34), at.y + S(36)), S(34));
        wordmark(draw, ImVec2(at.x + S(86), at.y - S(2)), S(52));
        const float kicker = S(13.5f);
        spacedText(draw, fonts_.kicker, kicker, ImVec2(at.x + S(88), at.y + S(52)), col(kPaperDim), "СОЗДАНО",
                   0.14f);
        spacedText(draw, fonts_.kicker, kicker,
                   ImVec2(at.x + S(88) + spacedWidth(fonts_.kicker, kicker, "СОЗДАНО ", 0.14f), at.y + S(52)),
                   col(kPaper), upper(kAuthor).c_str(), 0.14f);
        ImGui::Dummy(ImVec2(0, S(78)));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), S(10)));
        ImGui::PushStyleColor(ImGuiCol_Text, vec(kLogText));
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted("Spidy помещает вас внутрь Marvel's Spider-Man Remastered: ваша голова — камера, каждая рука стреляет своей паутиной, и вы раскачиваетесь, рвёте и бросаете своими руками.");
        ImGui::TextUnformatted("Spidy ничего не меняет в папке игры. Он подключается к игре во время работы и возвращает всё изменённое при остановке VR.");
        ImGui::TextUnformatted("Делитесь Spidy? Делитесь исходным zip с сохранённой благодарностью, чтобы игроки получили рабочие файлы и знали, где искать обновления.");
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, S(2)));
        ImGui::PushStyleColor(ImGuiCol_Text, vec(kFaint));
        ImGui::PushTextWrapPos(0);
        ImGui::TextUnformatted("Бесплатный фанатский проект, не связанный с Insomniac Games, Sony Interactive Entertainment, Marvel или Valve и не одобренный ими. Вам нужна своя копия игры в Steam.");
        ImGui::Text("Spidy %s. Использует OpenXR loader (Apache 2.0), MinHook (BSD), Dear ImGui (MIT), Python (PSF) "
                    "и шрифты Golos Text, Roboto Condensed и Balsamiq Sans (SIL OFL).",
                    kVersion);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        if (link("Уведомления третьих лиц") && !scan_.root.empty())
            openPath((std::filesystem::path(scan_.root) / L"THIRD_PARTY_NOTICES.md").wstring());
        ImGui::PopStyleVar();
        ImGui::Dummy(ImVec2(0, S(2)));
    }
    endCard();
    ImGui::SetCursorScreenPos(ImVec2(base.x, ImGui::GetItemRectMax().y + gap));
    if (beginCard("##pc", ImVec2(leftWidth, 0), ImGuiChildFlags_AutoResizeY)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(8), S(8)));
        cardTitle("На этом ПК");
        const float buttonWidth = ImGui::GetContentRegionAvail().x;
        if (button("Ярлыки на рабочем столе и в «Пуске»", buttonWidth, Ink::plain, kShortcut)) {
            std::string error;
            shortcutMessage_ = createShortcuts(error) ? "Ярлыки добавлены: ищите Spidy VR." : error;
            settings_.shortcutsAsked = true;
            save();
        }
        if (button("Открыть папку отчётов", buttonWidth, Ink::plain, kFolder) && !scan_.root.empty())
            openPath((std::filesystem::path(scan_.root) / L"reports").wstring());
        if (button("Открыть папку Spidy", buttonWidth, Ink::plain, kFolderOpen) && !scan_.root.empty())
            openPath(scan_.root);
        ImGui::PopStyleVar();
        if (!shortcutMessage_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
            ImGui::TextWrapped("%s", shortcutMessage_.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::Dummy(ImVec2(0, S(2)));
    }
    endCard();
    ImGui::SetCursorScreenPos(ImVec2(base.x, ImGui::GetItemRectMax().y + gap));
    updatesCard(leftWidth);
    // Right: Ko-fi and the Discord, as the README has them.
    ImGui::SetCursorScreenPos(ImVec2(base.x + leftWidth + gap, base.y));
    ImGui::BeginGroup();
    supportCards(rightWidth);
    ImGui::EndGroup();
    ImGui::EndChild();
}

void App::supportCards(float width) {
    struct Card {
        const char* id;
        Rgb accent, dots;
        const char* kicker;
        const char* lines[2];
        Caption paper;
        const char* words;
        const char* loud;
        const char* address;
        const char* url;
        bool tipJar; // keylined in its yellow, its address a button with a heart
    };
    // The README's two cards, dark as the other cards; the tip jar in yellow, as in the header (the two reasons
    // for a tip are Ilya's).
    const Card cards[] = {
        {"##kofiCard", kYellow, kWarmDots, "Spidy бесплатен. AI-токены — нет.", {"Купите мне", "кофе"},
         Caption::narrator, "Ваш донат оплачивает обновления.", "И следующую полную VR-конвертацию.",
         "ko-fi.com/ilyamezerowsky", kKofiUrl, true},
        {"##discordCard", kAccentHover, kDotsStrong, "Где обитают игроки", {"Заходите в", "Discord"},
         Caption::narrator, "Новости релизов, помощь и клипы.", "Заходите.", "discord.gg/x27ZXDpdNt", kDiscordUrl,
         false},
    };
    for (const auto& card : cards) {
        auto* draw = ImGui::GetWindowDrawList();
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const float pad = S(22), kickerSize = S(13.5f), headSize = S(42), addressSize = S(16);
        const float captionWidth = width - pad * 2;
        // Measured first, drawn after: the card is as tall as what it holds.
        const float captionHeight = captionBox(nullptr, at, captionWidth, card.words, card.paper, card.loud);
        const float height = pad + kickerSize + S(12) + headSize * 1.7f + S(14) + captionHeight + S(18) +
                             addressSize + S(16) + pad;
        const ImVec2 end(at.x + width, at.y + height);
        const bool clicked = ImGui::InvisibleButton(card.id, ImVec2(width, height));
        handCursor();
        const bool hovered = ImGui::IsItemHovered();
        draw->AddRectFilled(at, end, col(hovered ? kSurfaceHigh : kSurface));
        const float reach = width * 0.7f;
        halftone(draw, ImVec2(end.x - reach, at.y + S(2)), ImVec2(end.x - S(2), end.y - S(2)), S(10), col(card.dots),
                 [&](ImVec2 p) { return 0.9f - std::hypot(end.x - p.x, end.y - p.y) / reach; });
        if (card.tipJar)
            draw->AddRect(at, end, col(kYellow), 0, 0, S(1.5f));
        else
            draw->AddRect(at, end, col(hovered ? kFaint : kLine));
        float y = at.y + pad;
        // The kicker after a slash in the card's colour, the headline's second line in it.
        slanted(draw, ImVec2(at.x + pad, y + kickerSize * 0.18f), ImVec2(at.x + pad + S(4), y + kickerSize * 0.86f),
                col(card.accent));
        spacedText(draw, fonts_.kicker, kickerSize, ImVec2(at.x + pad + S(14), y), col(kPaperDim),
                   upper(card.kicker).c_str(), 0.12f);
        y += kickerSize + S(12);
        // The misprint on the white line only: on a coloured one its ghosts shimmer.
        misprint(draw, fonts_.display, headSize, ImVec2(at.x + pad, y), col(kPaper), upper(card.lines[0]).c_str());
        draw->AddText(fonts_.display, headSize, ImVec2(at.x + pad, y + headSize * 0.82f), col(card.accent),
                      upper(card.lines[1]).c_str());
        y += headSize * 1.7f + S(14);
        captionBox(draw, ImVec2(at.x + pad, y), captionWidth, card.words, card.paper, card.loud);
        y += captionHeight + S(18);
        // Its address as a button, at the right.
        const char* heart = card.tipJar && fonts_.icons ? kHeart : nullptr;
        const float heartWidth = heart ? measure(fonts_.label, addressSize, heart).x + S(8) : 0;
        const float addressWidth = measure(fonts_.label, addressSize, card.address).x + heartWidth + S(32);
        const ImVec2 pill(end.x - pad - addressWidth, y), pillEnd(end.x - pad, y + addressSize + S(16));
        const ImU32 lettering = col(card.tipJar ? kYellow : kPaper);
        draw->AddRectFilled(pill, pillEnd, col(hovered ? kSurfaceHover : kSurfaceHigh), S(4));
        draw->AddRect(pill, pillEnd, card.tipJar ? col(kYellow) : col(hovered ? kFaint : kLine), S(4), 0,
                      S(card.tipJar ? 1.5f : 1));
        if (heart)
            draw->AddText(fonts_.label, addressSize, ImVec2(pill.x + S(16), pill.y + S(7)), lettering, heart);
        draw->AddText(fonts_.label, addressSize, ImVec2(pill.x + S(16) + heartWidth, pill.y + S(8)), lettering,
                      card.address);
        if (clicked)
            openUrl(card.url);
        ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + height + S(18)));
    }
    ImGui::Dummy(ImVec2(width, 0));
}

void App::updatesCard(float width) {
    if (!beginCard("##updates", ImVec2(width, 0), ImGuiChildFlags_AutoResizeY))
        return endCard();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), S(8)));
    cardTitle("Обновления");
    ImGui::PopStyleVar();
    const auto& release = update_.release;
    const bool available = release && (update_.state == UpdateState::available ||
                                       update_.state == UpdateState::installFailed);
    std::string status;
    switch (update_.state) {
    case UpdateState::idle:
        status = installFolder_.empty() ? "Этот лаунчер запущен из репозитория Spidy, который обновляет git."
                                        : "Ещё не проверено.";
        break;
    case UpdateState::checking: status = "Запрос к GitHub о новейшей Spidy..."; break;
    case UpdateState::current:
        status = format("Spidy %s — новейшая версия (проверено %s).", kVersion, update_.checkedAt.c_str());
        break;
    case UpdateState::available: status = format("Вышла Spidy %s: у вас %s.", release->version.c_str(), kVersion); break;
    case UpdateState::checkFailed: status = "Проверка не удалась. " + update_.message; break;
    case UpdateState::downloading:
    case UpdateState::installing:
    case UpdateState::installed: status = format("Обновление до Spidy %s.", release->version.c_str()); break;
    case UpdateState::installFailed: status = "Обновление не удалось. " + update_.message; break;
    }
    ImGui::PushStyleColor(ImGuiCol_Text, vec(kLogText));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, S(8)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(10), 0));
    option("Проверять при запуске Spidy", "Спрашивает GitHub о новой Spidy. Обновление ждёт вашего клика.", S(42), [&] {
        if (toggle("##updateCheck", &settings_.updateCheck))
            save();
    });
    ImGui::PopStyleVar();
    const float half = (ImGui::GetContentRegionAvail().x - S(10)) * 0.5f;
    if (available && !installFolder_.empty()) {
        // The Play tab's banner shows how it goes.
        const std::string blocker = updateBlocker();
        ImGui::BeginDisabled(!blocker.empty());
        if (button("Обновить сейчас", half, Ink::primary)) {
            updateLater_ = false;
            tab_ = Tab::play;
            updater_.install();
        }
        ImGui::EndDisabled();
        if (!blocker.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            tip(blocker.c_str());
    } else {
        ImGui::BeginDisabled(updater_.busy() || update_.state == UpdateState::installed);
        if (button("Проверить сейчас", half, Ink::plain, kRefresh)) {
            updateLater_ = false;
            updater_.check();
        }
        ImGui::EndDisabled();
    }
    ImGui::SameLine(0, S(10));
    if (button("Все релизы", half, Ink::plain, kOpen))
        openUrl(kReleasesUrl);
    ImGui::Dummy(ImVec2(0, S(4)));
    endCard();
}

void App::modals() {
    if (wantClose_) {
        ImGui::OpenPopup("VR работает");
        wantClose_ = false;
    }
    if (wantAdministrator_) {
        ImGui::OpenPopup("Нужны права администратора");
        wantAdministrator_ = false;
    }
    if (wantCloseGame_) {
        ImGui::OpenPopup("Закрыть игру?");
        wantCloseGame_ = false;
    }
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    const auto dialog = [&](const char* name, const std::string& message, const char* yes, const char* no) -> int {
        int answer = -1;
        ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(S(480), 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(24), S(22)));
        if (ImGui::BeginPopupModal(name, nullptr,
                                   ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_AlwaysAutoResize)) {
            misprint(ImGui::GetWindowDrawList(), fonts_.display, S(30), ImGui::GetCursorScreenPos(), col(kPaper),
                     upper(name).c_str());
            ImGui::Dummy(ImVec2(0, S(32)));
            ImGui::PushStyleColor(ImGuiCol_Text, vec(kPaperDim));
            ImGui::TextWrapped("%s", message.c_str());
            ImGui::PopStyleColor();
            ImGui::Dummy(ImVec2(0, S(10)));
            const float width = (ImGui::GetContentRegionAvail().x - S(12)) * 0.5f;
            if (button(yes, width, Ink::primary))
                answer = 1;
            ImGui::SameLine(0, S(12));
            if (button(no, width) || ImGui::IsKeyPressed(ImGuiKey_Escape))
                answer = 0;
            if (answer >= 0)
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
        return answer;
    };
    if (dialog("VR работает", "Закрытие Spidy сначала останавливает VR: он возвращает игру и сохраняет отчёт о сессии. Игра продолжает работать.",
               "Остановить VR и закрыть", "Продолжить игру") == 1) {
        session_.requestStop();
        closeAfterStop_ = true;
    }
    if (ImGui::IsPopupOpen("Нужны права администратора")) {
        // The session's own words for what runs as administrator (Steam, or a game that is already running).
        std::string reason;
        for (auto it = log_.rbegin(); it != log_.rend() && reason.empty(); ++it)
            if (it->text.rfind("Spidy VR недоступен: ", 0) == 0)
                reason = it->text.substr(22) + "\n\n";
        if (dialog("Нужны права администратора",
                   reason + "Spidy может перезапуститься от администратора; Windows попросит разрешение.",
                   "Перезапустить от администратора", "Не сейчас") == 1)
            restartElevated();
    }
    if (ImGui::IsPopupOpen("Закрыть игру?")) {
        // The session's own words: VR already ran in that game, or another Spidy build is in it.
        std::string reason;
        for (auto it = log_.rbegin(); it != log_.rend() && reason.empty(); ++it)
            if (it->text.rfind("Spidy VR недоступен: ", 0) == 0)
                reason = it->text.substr(22) + "\n\n";
        if (dialog("Закрыть игру?",
                   reason + "Spidy может закрыть её, как её кнопка выхода (игра сохранится), затем запустить игру и VR снова.",
                   "Закрыть и запустить VR", "Не сейчас") == 1)
            start(true);
    }
    profileModals();
}

} // namespace launcher
