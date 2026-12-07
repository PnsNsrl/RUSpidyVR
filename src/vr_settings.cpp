#include "spidy/vr_settings.hpp"
#include "spidy/recording_fov.hpp"
#include "spidy/seated.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <span>

namespace spidy::vr_settings {
namespace {
constexpr const char* swingChoices[] = {"10 М/С", "15 М/С", "20 М/С", "25 М/С", "32 М/С",
                                        "40 М/С", "48 М/С", "56 М/С", "65 М/С"};
constexpr const char* snapChoices[] = {"ВЫКЛ.", "15\xC2\xB0", "30\xC2\xB0", "45\xC2\xB0", "60\xC2\xB0", "90\xC2\xB0"};
constexpr const char* smoothChoices[] = {"ВЫКЛ.",          "60\xC2\xB0/\xD0\xA1",  "90\xC2\xB0/\xD0\xA1",
                                         "120\xC2\xB0/\xD0\xA1", "180\xC2\xB0/\xD0\xA1", "240\xC2\xB0/\xD0\xA1"};
constexpr const char* hapticChoices[] = {"ВЫКЛ.", "25%", "50%", "75%", "100%"};
constexpr const char* weightChoices[] = {"40%", "60%", "80%", "100%", "125%", "150%", "200%", "250%", "300%"};
constexpr const char* screenChoices[] = {"МАЛЫЙ", "СРЕДНИЙ", "БОЛЬШОЙ"};
// CALIBRATE BODY, a switch with names of its own: ON RESUME asks for the T-pose
// as soon as play resumes.
constexpr const char* calibrateChoices[] = {"НЕТ", "ПРИ ВОЗОБНОВЛЕНИИ"};
// WEB BUTTON, a switch named by the button that webs: TRIGGER swaps it with the grip.
constexpr const char* webButtonChoices[] = {"ГРИПС", "КУРОК"};
// WEB STYLE, a switch named by how webs behave: ARCADE passes thin things by.
constexpr const char* webStyleChoices[] = {"РЕАЛИСТИЧНО", "АРКАДА"};
// VIEW, a switch named by what the headset shows: GAME SCREEN is the game as
// it is, its own picture on the screen ahead, as menus are, in 3D.
constexpr const char* viewChoices[] = {"VR", "ЭКРАН ИГРЫ"};
constexpr const char* hudChoices[] = {"ВЫКЛ.", "МАЛЫЙ", "СРЕДНИЙ", "БОЛЬШОЙ"};
constexpr const char* flipSpeedChoices[] = {"90\xC2\xB0/\xD0\xA1",  "120\xC2\xB0/\xD0\xA1", "150\xC2\xB0/\xD0\xA1", "180\xC2\xB0/\xD0\xA1",
                                            "240\xC2\xB0/\xD0\xA1", "300\xC2\xB0/\xD0\xA1", "360\xC2\xB0/\xD0\xA1", "480\xC2\xB0/\xD0\xA1"};
constexpr const char* depthChoices[] = {"ВЫКЛ.", "НИЗКИЙ", "СРЕДНИЙ", "ВЫСОКИЙ"};
constexpr const char* nearClipChoices[] = {"1 СМ", "1.5 СМ", "2 СМ", "3 СМ", "5 СМ", "7.5 СМ", "10 СМ"};
static_assert(std::size(nearClipChoices) == std::size(nearClips));
// RECORDING FOV: the least the monitor's view shows across (recording_fov.hpp).
constexpr const char* recordingFovChoices[] = {"ВЫКЛ.",          "70\xC2\xB0",  "90\xC2\xB0",
                                               "110\xC2\xB0", "120\xC2\xB0", "130\xC2\xB0",
                                               "140\xC2\xB0", "150\xC2\xB0", "160\xC2\xB0"};
static_assert(std::size(recordingFovChoices) == std::size(recording_fov::choices));
// UI STYLE, a list (ui_style.hpp's UiStyle in order) so that a style can
// come after them: COMIC, the printed marks, or TECH, the game's own look.
constexpr int uiStyles[] = {0, 1};
constexpr const char* uiStyleChoices[] = {"КОМИКС", "ТЕХ"};
static_assert(std::size(uiStyleChoices) == std::size(uiStyles));
// BLOW SOUNDS: the game's own melee impacts, Spidy's own tones, or none.
constexpr int blowSoundSteps[] = {0, 1, 2};
constexpr const char* blowSoundChoices[] = {"ИГРА", "SPIDY", "ВЫКЛ."};
static_assert(std::size(blowSoundChoices) == std::size(blowSoundSteps));
// EYE AIM: what the eyes aim (Values::eyeAim's bits, eyeAimShots and eyeAimZips).
constexpr int eyeAimSteps[] = {0, eyeAimShots, eyeAimZips, eyeAimShots | eyeAimZips};
constexpr const char* eyeAimChoices[] = {"ВЫКЛ.", "ПАУТИННЫЕ ШАРЫ", "ПОДТЯГИВАНИЯ", "ОБА"};
static_assert(std::size(eyeAimChoices) == std::size(eyeAimSteps));
// HEIGHT: AUTO, then the player's own.
constexpr const char* heightChoices[] = {"АВТО",   "150 СМ", "160 СМ", "165 СМ", "170 СМ",
                                         "175 СМ", "180 СМ", "185 СМ", "190 СМ"};
static_assert(std::size(heightChoices) == std::size(heights));
// The realistic flips' rows (RealisticFlipSettings).
constexpr int automaticStrengths[] = {25, 50, 75, 100};
constexpr const char* automaticStrengthChoices[] = {"25%", "50%", "75%", "100%"};
constexpr int automaticSpeeds[] = {90, 120, 180, 240, 360};
constexpr const char* automaticSpeedChoices[] = {"90\xC2\xB0/\xD0\xA1", "120\xC2\xB0/\xD0\xA1", "180\xC2\xB0/\xD0\xA1",
                                                 "240\xC2\xB0/\xD0\xA1", "360\xC2\xB0/\xD0\xA1"};
constexpr int automaticMinimumSpeeds[] = {3, 5, 8, 12, 16};
constexpr const char* automaticMinimumChoices[] = {"3 М/С", "5 М/С", "8 М/С", "12 М/С", "16 М/С"};
constexpr int automaticResponses[] = {100, 200, 350, 500, 750};
constexpr const char* automaticResponseChoices[] = {"100 МС", "200 МС", "350 МС", "500 МС", "750 МС"};
constexpr int automaticHandStrengths[] = {0, 25, 50, 75, 100, 150, 200};
constexpr const char* automaticHandStrengthChoices[] = {"0%", "25%", "50%", "75%", "100%", "150%", "200%"};
constexpr int automaticFalloffs[] = {500, 1000, 1500, 2000, 3000};
constexpr const char* automaticFalloffChoices[] = {"БЫСТРО", "УСКОРЕНО", "СРЕДНЕ", "МЕДЛЕННО", "ОЧЕНЬ МЕДЛЕННО"};
constexpr int automaticHandThresholds[] = {50, 100, 150, 200, 300};
constexpr const char* automaticHandThresholdChoices[] = {"0.5 М/С", "1 М/С", "1.5 М/С", "2 М/С", "3 М/С"};
static_assert(std::size(automaticStrengthChoices) == std::size(automaticStrengths) &&
              std::size(automaticSpeedChoices) == std::size(automaticSpeeds) &&
              std::size(automaticMinimumChoices) == std::size(automaticMinimumSpeeds) &&
              std::size(automaticResponseChoices) == std::size(automaticResponses) &&
              std::size(automaticHandStrengthChoices) == std::size(automaticHandStrengths) &&
              std::size(automaticFalloffChoices) == std::size(automaticFalloffs) &&
              std::size(automaticHandThresholdChoices) == std::size(automaticHandThresholds));
constexpr int screenSizes[] = {0, 1, 2};
constexpr int hudSizes[] = {0, 1, 2, 3};
constexpr int depthSteps[] = {0, 1, 2, 3};
// A level: OFF, then LOW, MEDIUM and HIGH (ELASTIC WEB, SOFT RELEASE).
constexpr int levelSteps[] = {0, 1, 2, 3};
constexpr const char* levelChoices[] = {"ВЫКЛ.", "НИЗКИЙ", "СРЕДНИЙ", "ВЫСОКИЙ"};
static_assert(std::size(swingChoices) == std::size(swingSpeeds) && std::size(snapChoices) == std::size(snapTurns) &&
              std::size(smoothChoices) == std::size(smoothTurns) &&
              std::size(hapticChoices) == std::size(hapticLevels) && std::size(screenChoices) == std::size(screenSizes) &&
              std::size(weightChoices) == std::size(weights) && std::size(hudChoices) == std::size(hudSizes) &&
              std::size(flipSpeedChoices) == std::size(flipSpeeds) &&
              std::size(depthChoices) == std::size(depthSteps) && std::size(depthSteps) == std::size(screenDepths));
static_assert(std::size(levelChoices) == std::size(levelSteps));
// SLINGSHOT SPEED: 0 keeps the launch under the swing's speed limit.
constexpr int slingshotSpeeds[] = {0, 20, 40, 50, 65, 100, 150, 200, 300};
constexpr const char* slingshotSpeedChoices[] = {"ПРЕДЕЛ РАСКАЧКИ", "20 М/С",  "40 М/С",  "50 М/С", "65 М/С",
                                                 "100 М/С",     "150 М/С", "200 М/С", "300 М/С"};
static_assert(std::size(slingshotSpeedChoices) == std::size(slingshotSpeeds));
// RECORDING SMOOTHING: off, then slower and slower turns.
constexpr int recordingSmoothings[] = {0, 10, 20, 30, 40, 50, 60, 80, 100};
constexpr const char* recordingSmoothingChoices[] = {"ВЫКЛ.", "10", "20", "30", "40", "50", "60", "80", "100"};
static_assert(std::size(recordingSmoothingChoices) == std::size(recordingSmoothings));
// WEB RANGE, m, and WEB SPEED (off, then slow to fast).
constexpr int webRanges[] = {10, 25, 50, 100, 150, 200, 300, 500, 1000};
constexpr const char* webRangeChoices[] = {"10 М",  "25 М",  "50 М",  "100 М", "150 М",
                                           "200 М", "300 М", "500 М", "1000 М"};
static_assert(std::size(webRangeChoices) == std::size(webRanges));
constexpr int webSpeeds[] = {0, 1, 2, 3};
constexpr const char* webSpeedChoices[] = {"ВЫКЛ.", "МЕДЛЕННО", "СРЕДНЕ", "БЫСТРО"};
static_assert(std::size(webSpeedChoices) == std::size(webSpeeds));
constexpr int singleHandYankStrengths[] = {50, 75, 100, 125, 150, 200, 250, 300};
constexpr const char* singleHandYankStrengthChoices[] = {"50%",  "75%",  "100%", "125%",
                                                         "150%", "200%", "250%", "300%"};
static_assert(std::size(singleHandYankStrengthChoices) == std::size(singleHandYankStrengths));
constexpr int webAngles[] = {-45, -30, -15, 0, 15, 30, 45};
constexpr const char* webAngleChoices[] = {"ВНИЗ 45", "ВНИЗ 30", "ВНИЗ 15", "0", "ВВЕРХ 15", "ВВЕРХ 30", "ВВЕРХ 45"};
static_assert(std::size(webAngleChoices) == std::size(webAngles));
constexpr int dodgeTumbles[] = {0, 1, 2};
constexpr const char* dodgeTumbleChoices[] = {"ВЫКЛ.", "НАКЛОН", "ОБОРОТ"};
static_assert(std::size(dodgeTumbleChoices) == std::size(dodgeTumbles));
constexpr int nativeRunPercents[] = {50, 60, 70, 80, 90};
constexpr const char* nativeRunPercentChoices[] = {"50%", "60%", "70%", "80%", "90%"};
static_assert(std::size(nativeRunPercentChoices) == std::size(nativeRunPercents));
constexpr int earlyJumps[] = {0, 1, 2};
constexpr const char* earlyJumpChoices[] = {"ВЫКЛ.", "БЫСТРОЕ НАЖАТИЕ", "БЕГ"};
static_assert(std::size(earlyJumpChoices) == std::size(earlyJumps));
constexpr int webAimSources[] = {0, 1};
constexpr const char* webAimSourceChoices[] = {"КОНТРОЛЛЕР", "ПРЕДПЛЕЧЬЕ МОДЕЛИ"};
static_assert(std::size(webAimSourceChoices) == std::size(webAimSources));
constexpr int forearmAimLimits[] = {35, 60, 90, 180};
constexpr const char* forearmAimLimitChoices[] = {"35 ГРАД", "60 ГРАД", "90 ГРАД", "БЕЗ ПРЕДЕЛА"};
static_assert(std::size(forearmAimLimitChoices) == std::size(forearmAimLimits));
constexpr int webLandingImpactSteps[] = {12, 16, 20, 24, 28, 32, 40};
constexpr const char* webLandingImpactChoices[] = {"12 М/С", "16 М/С", "20 М/С", "24 М/С",
                                                   "28 М/С", "32 М/С", "40 М/С"};
static_assert(std::size(webLandingImpactChoices) == std::size(webLandingImpactSteps));
constexpr int forearmBlends[] = {0, 25, 50, 75, 100};
constexpr const char* forearmBlendChoices[] = {"0%", "25%", "50%", "75%", "100%"};
static_assert(std::size(forearmBlendChoices) == std::size(forearmBlends));
// PLAY STYLE: the presets in their order, then CUSTOM, which the row shows
// for values that are no preset's and which choosing does nothing.
constexpr const char* playStyleChoices[] = {"АРКАДА", "БАЛАНС", "ПРО", "СВОЙ"};
static_assert(std::size(playStyleChoices) == presetCount + 1);
// CUTSCENES, a switch named by where a scene plays.
constexpr const char* cutsceneChoices[] = {"ЭКРАН ИГРЫ", "ОТ ПЕРВОГО ЛИЦА"};
} // namespace

std::span<const int> steps(Item item) {
    switch (item) {
    case Item::swingSpeed:
        return swingSpeeds;
    case Item::snapTurn:
        return snapTurns;
    case Item::smoothTurn:
        return smoothTurns;
    case Item::haptics:
    case Item::bodyHaptics:
        return hapticLevels;
    case Item::screenSize:
        return screenSizes;
    case Item::weight:
        return weights;
    case Item::hud:
        return hudSizes;
    case Item::flipSpeed:
        return flipSpeeds;
    case Item::screenDepth:
        return depthSteps;
    case Item::elasticWeb:
    case Item::softRelease:
    case Item::comfortVignette:
        return levelSteps;
    case Item::slingshotSpeed:
        return slingshotSpeeds;
    case Item::recordingSmoothing:
        return recordingSmoothings;
    case Item::webRange:
        return webRanges;
    case Item::webSpeed:
        return webSpeeds;
    case Item::singleHandYankStrength:
        return singleHandYankStrengths;
    case Item::webAngle:
        return webAngles;
    case Item::dodgeTumble:
        return dodgeTumbles;
    case Item::earlyJump:
        return earlyJumps;
    case Item::webAimSource:
        return webAimSources;
    case Item::forearmBlend:
        return forearmBlends;
    case Item::forearmAimLimit:
        return forearmAimLimits;
    case Item::webLandingImpact:
        return webLandingImpactSteps;
    case Item::nativeRunAt:
        return nativeRunPercents;
    case Item::nearClip:
        return nearClips;
    case Item::recordingFov:
        return recording_fov::choices;
    case Item::uiStyle:
        return uiStyles;
    case Item::blowSounds:
        return blowSoundSteps;
    case Item::height:
        return heights;
    case Item::eyeAim:
        return eyeAimSteps;
    case Item::automaticStrength:
        return automaticStrengths;
    case Item::automaticSpeed:
        return automaticSpeeds;
    case Item::automaticMinimumSpeed:
        return automaticMinimumSpeeds;
    case Item::automaticResponse:
        return automaticResponses;
    case Item::automaticHandStrength:
        return automaticHandStrengths;
    case Item::automaticFalloff:
        return automaticFalloffs;
    case Item::automaticHandThreshold:
        return automaticHandThresholds;
    default:
        return {};
    }
}
namespace {
float numberOf(Item item, const Values& v) {
    switch (item) {
    case Item::swingSpeed:
        return v.swingSpeed;
    case Item::snapTurn:
        return static_cast<float>(v.snapTurn);
    case Item::smoothTurn:
        return static_cast<float>(v.smoothTurn);
    case Item::haptics:
        return static_cast<float>(v.haptics);
    case Item::bodyHaptics:
        return static_cast<float>(v.bodyHaptics);
    case Item::screenSize:
        return static_cast<float>(v.screenSize);
    case Item::weight:
        return static_cast<float>(v.weight);
    case Item::hud:
        return static_cast<float>(v.hud);
    case Item::flipSpeed:
        return static_cast<float>(v.flipSpeed);
    case Item::screenDepth:
        return static_cast<float>(v.screenDepth);
    case Item::elasticWeb:
        return static_cast<float>(v.elasticWeb);
    case Item::softRelease:
        return static_cast<float>(v.softRelease);
    case Item::comfortVignette:
        return static_cast<float>(v.comfortVignette);
    case Item::slingshotSpeed:
        return static_cast<float>(v.slingshotSpeed);
    case Item::recordingSmoothing:
        return static_cast<float>(v.recordingSmoothing);
    case Item::webRange:
        return static_cast<float>(v.webRange);
    case Item::webSpeed:
        return static_cast<float>(v.webSpeed);
    case Item::singleHandYankStrength:
        return static_cast<float>(v.singleHandYankPercent);
    case Item::webAngle:
        return static_cast<float>(v.webAngle);
    case Item::dodgeTumble:
        return static_cast<float>(v.dodgeTumble);
    case Item::earlyJump:
        return static_cast<float>(v.earlyJump);
    case Item::webAimSource:
        return static_cast<float>(v.webAimSource);
    case Item::forearmBlend:
        return static_cast<float>(v.forearmBlend);
    case Item::forearmAimLimit:
        return static_cast<float>(v.forearmAimLimit);
    case Item::webLandingImpact:
        return static_cast<float>(v.webLandingImpact);
    case Item::nativeRunAt:
        return static_cast<float>(v.nativeRunPercent);
    case Item::nearClip:
        return static_cast<float>(v.nearClipMm);
    case Item::recordingFov:
        return static_cast<float>(v.recordingFov);
    case Item::uiStyle:
        return static_cast<float>(v.uiStyle);
    case Item::blowSounds:
        return static_cast<float>(v.blowSounds);
    case Item::height:
        return static_cast<float>(v.heightCm);
    case Item::eyeAim:
        return static_cast<float>(v.eyeAim);
    case Item::automaticStrength:
        return static_cast<float>(v.automaticStrength);
    case Item::automaticSpeed:
        return static_cast<float>(v.automaticSpeed);
    case Item::automaticMinimumSpeed:
        return static_cast<float>(v.automaticMinimumSpeed);
    case Item::automaticResponse:
        return static_cast<float>(v.automaticResponse);
    case Item::automaticHandStrength:
        return static_cast<float>(v.automaticHandStrength);
    case Item::automaticFalloff:
        return static_cast<float>(v.automaticFalloff);
    case Item::automaticHandThreshold:
        return static_cast<float>(v.automaticHandThreshold);
    default:
        return 0;
    }
}
// A switch setting's value (const for const values), or null for a list.
template <class V> auto switchOf(Item item, V& v) -> decltype(&v.aimMarkers) {
    switch (item) {
    case Item::webSlingshot:
        return &v.webSlingshot;
    case Item::betterClimbing:
        return &v.betterClimbing;
    case Item::smartAnchor:
        return &v.smartAnchor;
    case Item::swingAssist:
        return &v.swingAssist;
    case Item::twoHandZip:
        return &v.twoHandZip;
    case Item::ropeSteering:
        return &v.ropeSteering;
    case Item::combatVisuals:
        return &v.combatVisuals;
    case Item::aimMarkers:
        return &v.aimMarkers;
    case Item::airWebs:
        return &v.airWebs;
    case Item::calibrate:
        return &v.calibrate;
    case Item::flips:
        return &v.flips;
    case Item::controlledFlips:
        return &v.controlledFlips;
    case Item::webButton:
        return &v.triggerWebs;
    case Item::webStyle:
        return &v.arcadeWebs;
    case Item::handClimb:
        return &v.handClimb;
    case Item::wallRunCameraTilt:
        return &v.wallRunCameraTilt;
    case Item::joystickRunCamera:
        return &v.joystickRunCamera;
    case Item::halfPunchDamage:
        return &v.halfPunchDamage;
    case Item::enemyTypes:
        return &v.enemyTypes;
    case Item::webTie:
        return &v.webTie;
    case Item::webLines:
        return &v.webLines;
    case Item::airFists:
        return &v.airFists;
    case Item::view:
        return &v.flatScreen;
    case Item::realisticFlips:
        return &v.realisticFlips;
    case Item::automaticReleaseFlip:
        return &v.automaticReleaseFlip;
    case Item::automaticAirBrake:
        return &v.automaticAirBrake;
    case Item::automaticCombat:
        return &v.automaticCombat;
    case Item::hapticWebs:
        return &v.hapticWebs;
    case Item::hapticWind:
        return &v.hapticWind;
    case Item::hapticCombat:
        return &v.hapticCombat;
    case Item::hapticMovement:
        return &v.hapticMovement;
    case Item::reelHaptics:
        return &v.reelHaptics;
    case Item::swingHaptics:
        return &v.swingHaptics;
    case Item::pcMedia:
        return &v.pcMedia;
    case Item::nativeRun:
        return &v.nativeRun;
    case Item::airSlingshot:
        return &v.airSlingshot;
    case Item::wristShooters:
        return &v.wristShooters;
    case Item::spidyRun:
        return &v.spidyRun;
    case Item::spidyRunFromStanding:
        return &v.spidyRunFromStanding;
    case Item::steadyStates:
        return &v.steadyStates;
    case Item::combatResponsive:
        return &v.combatResponsive;
    case Item::spidyRunJump:
        return &v.spidyRunJump;
    case Item::palmShooters:
        return &v.palmShooters;
    case Item::webLandingSmooth:
        return &v.webLandingSmooth;
    case Item::softLanding:
        return &v.softLanding;
    case Item::momentumLeap:
        return &v.momentumLeap;
    case Item::runLogs:
        return &v.runLogs;
    case Item::runCurve:
        return &v.runCurve;
    case Item::seated:
        return &v.seated;
    case Item::flipReprojection:
        return &v.flipReprojection;
    case Item::steadyHud:
        return &v.steadyHud;
    case Item::cutscenes:
        return &v.firstPersonCutscenes;
    default:
        return nullptr;
    }
}
} // namespace

Values sanitized(Values v) {
    v.swingSpeed = std::isfinite(v.swingSpeed) ? std::clamp(v.swingSpeed, 1.f, 65.f) : 32.f;
    v.snapTurn = std::clamp(v.snapTurn, 0, 90);
    v.smoothTurn = std::clamp(v.smoothTurn, 0, 360);
    v.haptics = std::clamp(v.haptics, 0, 100);
    v.bodyHaptics = std::clamp(v.bodyHaptics, 0, 100);
    v.screenSize = std::clamp(v.screenSize, 0, 2);
    v.weight = std::clamp(v.weight, 40, 300);
    v.hud = std::clamp(v.hud, 0, 3);
    v.flipSpeed = std::clamp(v.flipSpeed, 90, 480);
    v.screenDepth = std::clamp(v.screenDepth, 0, 3);
    v.elasticWeb = std::clamp(v.elasticWeb, 0, 3);
    v.softRelease = std::clamp(v.softRelease, 0, 3);
    v.comfortVignette = std::clamp(v.comfortVignette, 0, 3);
    v.slingshotSpeed = v.slingshotSpeed <= 0 ? 0 : std::clamp(v.slingshotSpeed, 20, 300);
    v.recordingSmoothing = std::clamp(v.recordingSmoothing, 0, 100);
    v.webRange = std::clamp(v.webRange, 10, 1000);
    v.webSpeed = std::clamp(v.webSpeed, 0, 3);
    v.singleHandYankPercent = std::clamp(v.singleHandYankPercent, 50, 300);
    v.webAngle = std::clamp(v.webAngle, -45, 45);
    v.dodgeTumble = std::clamp(v.dodgeTumble, 0, 2);
    v.earlyJump = std::clamp(v.earlyJump, 0, 2);
    v.webAimSource = std::clamp(v.webAimSource, 0, 1);
    v.forearmBlend = std::clamp(v.forearmBlend, 0, 100);
    v.forearmAimLimit = std::clamp(v.forearmAimLimit, 35, 180);
    v.webLandingImpact = std::clamp(v.webLandingImpact, 12, 40);
    v.nativeRunPercent = std::clamp(v.nativeRunPercent, 50, 90);
    v.nearClipMm = std::clamp(v.nearClipMm, nearClips[0], std::end(nearClips)[-1]);
    v.recordingFov = recording_fov::sanitized(v.recordingFov);
    v.uiStyle = std::clamp(v.uiStyle, uiStyles[0], std::end(uiStyles)[-1]);
    v.blowSounds = std::clamp(v.blowSounds, blowSoundSteps[0], std::end(blowSoundSteps)[-1]);
    v.heightCm = v.heightCm <= 0 ? 0 : std::clamp(v.heightCm, seated::minHeightCm, seated::maxHeightCm);
    v.eyeAim = std::clamp(v.eyeAim, 0, eyeAimShots | eyeAimZips);
    // The realistic flips' ranges, as RealisticFlip takes them.
    v.automaticStrength = std::clamp(v.automaticStrength, 25, 100);
    v.automaticSpeed = std::clamp(v.automaticSpeed, 90, 360);
    v.automaticMinimumSpeed = std::clamp(v.automaticMinimumSpeed, 3, 16);
    v.automaticResponse = std::clamp(v.automaticResponse, 100, 750);
    v.automaticHandStrength = std::clamp(v.automaticHandStrength, 0, 200);
    v.automaticFalloff = std::clamp(v.automaticFalloff, 500, 3000);
    v.automaticHandThreshold = std::clamp(v.automaticHandThreshold, 50, 300);
    return v;
}
const std::array<Row, 99>& rows() {
    // The help fits the game's description column beside the rows.
    static const std::array<Row, 99> all{{
        {Item::none, "ПАУТИНА", nullptr, {}},
        {Item::webStyle, "СТИЛЬ ПАУТИНЫ",
         "Аркада: паутина проходит сквозь тонкие предметы, раскачка держится над улицей.", webStyleChoices},
        {Item::webButton, "КНОПКА ПАУТИНЫ",
         "Какая кнопка стреляет и держит паутину; другая подматывает и стреляет шарами.", webButtonChoices},
        {Item::aimMarkers, "МАРКЕРЫ ПРИЦЕЛА", "Показывать, куда попадёт паутина.", {}},
        {Item::airWebs,
         "ПАУТИНА ДЕРЖИТСЯ В ВОЗДУХЕ",
         "Если рядом ничего нет, паутина держится в воздухе на дальности ПАУТИНЫ.",
         {}},
        {Item::smartAnchor,
         "УМНЫЙ ЯКОРЬ",
         "Без паутины в воздухе промах цепляется за реальную поверхность в узком конусе.",
         {}},
        {Item::webRange, "ДАЛЬНОСТЬ ПАУТИНЫ", "Как далеко достаёт паутина; в воздухе она держится на этом расстоянии.",
         webRangeChoices},
        {Item::webSpeed, "СКОРОСТЬ ПАУТИНЫ", "Паутина летит туда, куда липнет, затем мягко ловит. Выкл.: сразу.",
         webSpeedChoices},
        {Item::none, "РАСКАЧКА", nullptr, {}},
        {Item::swingSpeed, "ПРЕДЕЛ СКОРОСТИ РАСКАЧКИ", "Как быстро раскачка может нести вас.", swingChoices},
        {Item::weight, "ВЕС",
         "Насколько тяжёл полёт в раскачке и после отпускания. 100% — реальная гравитация.", weightChoices},
        {Item::elasticWeb, "ЭЛАСТИЧНАЯ ПАУТИНА", "Паутина растягивается под нагрузкой для мягкого приёма. Выше — мягче.",
         levelChoices},
        {Item::softRelease, "МЯГКОЕ ОТПУСКАНИЕ",
         "Последняя тяга паутины плавно угасает при отпускании. Выше — дольше.", levelChoices},
        {Item::swingAssist,
         "ПОМОЩЬ РАСКАЧКЕ",
         "При раскачке на стену вы замедляетесь до неё. Ваша линия остаётся вашей.",
         {}},
        {Item::webSlingshot,
         "ПАУТИННАЯ РОГАТКА",
         "Без авто-прыжка. Натяните две паутины, держите до вибрации, отпустите обе.",
         {}},
        {Item::slingshotSpeed, "СКОРОСТЬ РОГАТКИ",
         "Запуск с полного натяга: в пределах скорости раскачки или со своей.", slingshotSpeedChoices},
        {Item::betterClimbing,
         "ЛУЧШЕЕ ЛАЗАНИЕ",
         "Возьмите паутину обеими руками и тяните поочерёдно, чтобы подниматься.",
         {}},
        {Item::singleHandYankStrength, "СИЛА РЫВКА ОДНОЙ РУКОЙ",
         "Скорость от быстрого рывка одной рукой. 100% — как раньше; двумя без изменений.",
         singleHandYankStrengthChoices},
        {Item::twoHandZip,
         "РЫВОК ПАУТИНОЙ ДВУМЯ РУКАМИ",
         "Обе паутины в одну точку: резко отведите обе руки назад, чтобы рвануть к ней.",
         {}},
        {Item::ropeSteering,
         "УПРАВЛЕНИЕ ВЕРЁВКОЙ",
         "Держите паутину и свободной рукой и тяните вбок, чтобы повернуть раскачку.",
         {}},
        {Item::none, "КОМФОРТ", nullptr, {}},
        {Item::snapTurn, "ПОВОРОТ РЫВКАМИ", "Насколько поворачивает правый стик. Только когда ПЛАВНЫЙ ПОВОРОТ ВЫКЛ.",
         snapChoices},
        {Item::smoothTurn, "ПЛАВНЫЙ ПОВОРОТ", "Плавно поворачивает, пока вы держите правый стик. Выкл.: поворот рывками.",
         smoothChoices},
        {Item::none, "ТАКТИЛЬНАЯ ОТДАЧА", nullptr, {}},
        {Item::haptics, "ВИБРАЦИЯ КОНТРОЛЛЕРОВ", "Насколько сильно паутина, захваты и удары жужжат в руках.",
         hapticChoices},
        {Item::reelHaptics, "ТАКТИЛЬНАЯ ПОДМОТКА", "Подмотка паутины постукивает в руке, как лебёдка.", {}},
        {Item::swingHaptics,
         "ТАКТИЛЬНАЯ РАСКАЧКА",
         "Раскачка на натянутой паутине постукивает в руке, быстрее с ростом скорости.",
         {}},
        {Item::blowSounds, "ЗВУКИ УДАРОВ",
         "Как звучат ваши удары: попадания игры, тона Spidy или тишина.", blowSoundChoices},
        {Item::pcMedia,
         "МЕДИА ПК",
         "Телефон играет то же, что ПК (Spotify, браузер). Выкл.: папка Music.",
         {}},
        {Item::bodyHaptics, "ТАКТИЛЬНЫЙ КОСТЮМ",
         "Сила жилета, нарукавников и визора bHaptics: паутина, удары, Паучье чутьё.", hapticChoices},
        {Item::hapticWebs,
         "ТАКТИЛЬНАЯ ПАУТИНА",
         "Тактильная отдача паутины: выстрелы, удержания, тяга раскачки, рывки и захваты.",
         {}},
        {Item::hapticWind,
         "ТАКТИЛЬНЫЙ ВЕТЕР",
         "Тактильная отдача ветра, когда вы летите или падаете без паутины и стен.",
         {}},
        {Item::hapticCombat,
         "ТАКТИЛЬНЫЙ БОЙ",
         "Отдача ударов, попаданий, Паучьего чутья, уклонений, лечения и замедления.",
         {}},
        {Item::hapticMovement,
         "ТАКТИЛЬНОЕ ДВИЖЕНИЕ",
         "Тактильная отдача приземлений, стен, лазания и заряженных прыжков.",
         {}},
        {Item::none, "ЭКРАН", nullptr, {}},
        {Item::view, "ВИД VR", "Играйте в VR или в игру как есть на 3D-экране с управлением геймпадом.",
         viewChoices, Place::page},
        {Item::screenSize, "РАЗМЕР ЭКРАНА ИГРЫ", "Экран для меню, кат-сцен и плоского режима.",
         screenChoices},
        {Item::screenDepth, "ЭКРАН ИГРЫ 3D",
         "Кат-сцены и ВИД: ЭКРАН ИГРЫ получают глубину. Выше — ближе. Выкл.: плоские.", depthChoices},
        {Item::hud, "HUD", "Насколько крупно HUD игры показывается перед вами. Выкл.: в VR его нет.", hudChoices},
        {Item::uiStyle, "СТИЛЬ ИНТЕРФЕЙСА",
         "Свои метки Spidy, колесо гаджетов и шкалы: комикс или тех, как HUD.", uiStyleChoices},
        {Item::combatVisuals,
         "ВИЗУАЛ БОЯ",
         "Выкл.: без эффектов боя; свободные апперкоты и удары сверху. Чутьё остаётся.",
         {}},
        {Item::nearClip, "БЛИЖНЯЯ ОТСЕЧКА",
         "Как близко к глазам ещё видны предметы. Ближе — руки остаются в поле зрения.", nearClipChoices},
        {Item::recordingFov, "ПОЛЕ ЗРЕНИЯ ЗАПИСИ",
         "Вид такой ширины на мониторе для записи. Тратит частоту кадров; без меток Spidy.", recordingFovChoices},
        {Item::recordingSmoothing, "СГЛАЖИВАНИЕ ЗАПИСИ",
         "Смягчает поворот вида записи, не шлема. Выше — мягче.",
         recordingSmoothingChoices},
        {Item::none, "ТЕЛО", nullptr, {}},
        {Item::calibrate, "КАЛИБРОВАТЬ ТЕЛО",
         "Подгоните Spider-Man под себя: ПРИ ВОЗОБНОВЛЕНИИ держите оба курка в T-позе.", calibrateChoices},
        {Item::height, "РОСТ",
         "Ваш рост для размера Spider-Man и СИДЯ. АВТО измеряет его в шлеме.", heightChoices},
        {Item::seated,
         "СИДЯ",
         "Игра сидя: обзор поднимается до роста стоя. Перецентрируйтесь, когда сядете.",
         {}},
        {Item::none, "ЭКСПЕРИМЕНТАЛЬНОЕ", nullptr, {}},
        {Item::flips,
         "ПЕРЕВОРОТЫ",
         "Базовые перевороты стиком; с РЕАЛИСТИЧНЫМИ добавляют руление левым стиком.",
         {}},
        {Item::controlledFlips,
         "УПРАВЛЯЕМЫЕ ПЕРЕВОРОТЫ",
         "A включает перевороты левым стиком. Заменяет ПЕРЕВОРОТЫ; РЕАЛИСТИЧНЫЕ важнее.",
         {}},
        {Item::flipSpeed, "СКОРОСТЬ ПЕРЕВОРОТА", "Как быстро переворот крутит вас при полном отклонении стика.",
         flipSpeedChoices},
        {Item::handClimb,
         "ЛАЗАНИЕ РУКАМИ ПО СТЕНЕ",
         "Сожмите и тяните. Рука к стене — поворот. Левый стик: бег. A: прыжок.",
         {}},
        {Item::joystickRunCamera,
         "КАМЕРА БЕГА ПО СТЕНЕ ОТ СТИКА",
         "Вкл.: старый вид стены и пола. Выкл.: стик ведёт бег по стене по инерции.",
         {}},
        {Item::wallRunCameraTilt,
         "НАКЛОН КАМЕРЫ БЕГА ПО СТЕНЕ",
         "Мягко наклонять обзор с телом при беге по стене по горизонтали.",
         {}},
        {Item::halfPunchDamage,
         "ПОЛОВИНА УРОНА УДАРОВ",
         "Удары и паутинные удары: 50% урона. Подбрасывания и удары сверху не меняются.",
         {}},
        {Item::webTie,
         "ПАУТИННАЯ СТЯЖКА",
         "Враг в паутине, паутина — к стене: руки вместе, нажмите правый стик. Он прилип.",
         {}},
        {Item::webLines,
         "ПАУТИННЫЕ ЛИНИИ",
         "Паутины на две стены, руки вместе, нажмите правый стик: линия. Держите — рывок.",
         {}},
        {Item::eyeAim, "ПРИЦЕЛ ГЛАЗАМИ",
         "Шары и подтягивания идут за взглядом; нужен шлем с отслеживанием глаз.", eyeAimChoices},
        {Item::flipReprojection,
         "РЕПРОЕКЦИЯ ПЕРЕВОРОТОВ",
         "Перевороты, вращения и плавные повороты так же стабильны, как повороты головы.",
         {}},
        {Item::steadyHud,
         "СТАБИЛЬНЫЙ HUD",
         "HUD показывает сам шлем: он стоит на месте, когда игра отстаёт.",
         {}},
        {Item::nativeRun,
         "РОДНОЙ БЕГ",
         "Спринт по земле, перепрыгивания и бег по стенам. Порог задаёт РОДНОЙ БЕГ ПРИ.",
         {}},
        {Item::airSlingshot,
         "ВОЗДУШНАЯ РОГАТКА",
         "В воздухе: две натянутые паутины, отведите руки до жужжания, отпустите.",
         {}},
        {Item::webAngle, "УГОЛ ПАУТИНЫ", "Наклоняет паутину вверх или вниз от линии контроллера. 0 — как раньше.",
         webAngleChoices},
        {Item::wristShooters,
         "СТРЕЛЬБА С ЗАПЯСТИЙ",
         "Полный прицел по предплечью. ПРЕДПЛЕЧЬЕ МОДЕЛИ уже даёт это со смешиванием.",
         {}},
        {Item::dodgeTumble, "КУВЫРОК УКЛОНЕНИЯ",
         "Обзор наклоняется или оборачивается вместе с уклонением игры, чтобы вы видели.", dodgeTumbleChoices},
        {Item::runCurve,
         "КРИВАЯ БЕГА",
         "Только на земле: полный бег при 80% стика, скорость раньше. Выкл. — как раньше.",
         {}},
        {Item::nativeRunAt, "РОДНОЙ БЕГ ПРИ", "Отклонение стика, после которого РОДНОЙ БЕГ спринтует. 70%, как раньше.",
         nativeRunPercentChoices},
        {Item::runLogs,
         "ЖУРНАЛЫ ЗАПУСКА",
         "Журналы бега, прыжков и кадров в консоль и файл -diag.log для отправки.",
         {}},
        {Item::momentumLeap,
         "РАЗБЕЖНЫЙ ПРЫЖОК",
         "Заряженные прыжки сохраняют скорость. РАННИЙ ПРЫЖОК: БЕГ без заряда в спринте.",
         {}},
        {Item::earlyJump, "РАННИЙ ПРЫЖОК",
         "A прыгает раньше: короткое нажатие или сразу в беге. ВЫКЛ. — как раньше.", earlyJumpChoices},
        {Item::softLanding,
         "МЯГКОЕ ПРИЗЕМЛЕНИЕ",
         "Падение без паутины замедляется до 9 м/с прямо перед землёй. Выкл. — как раньше.",
         {}},
        {Item::spidyRun,
         "БЕГ SPIDY",
         "Приземлитесь быстро и бегите с этой скоростью, руля, пока она не спадёт.",
         {}},
        {Item::spidyRunFromStanding,
         "БЕГ СО СТОЯНИЯ",
         "С БЕГОМ SPIDY: стик до упора — начать со стояния. Выкл. — как раньше.",
         {}},
        {Item::webAimSource, "ПРИЦЕЛ ПАУТИНЫ",
         "ПРЕДПЛЕЧЬЕ МОДЕЛИ: паутина идёт по предплечью тела. КОНТРОЛЛЕР — как раньше.", webAimSourceChoices},
        {Item::forearmBlend, "СМЕШИВАНИЕ ПРЕДПЛЕЧЬЯ",
         "ПРИЦЕЛ ПАУТИНЫ: ПРЕДПЛЕЧЬЕ МОДЕЛИ — от контроллера (0%) до предплечья (100%).",
         forearmBlendChoices},
        {Item::webLandingSmooth,
         "МЯГКОЕ ПРИЗЕМЛЕНИЕ НА ПАУТИНЕ",
         "С паутиной в руке приземление ниже УДАРА ПАУТИНЫ мягкое и сохраняет скорость.",
         {}},
        {Item::webLandingImpact, "УДАР ПАУТИНЫ ПРИ ПРИЗЕМЛЕНИИ",
         "МЯГКОЕ ПРИЗЕМЛЕНИЕ НА ПАУТИНЕ: с этой скорости — тяжёлое приземление игры.",
         webLandingImpactChoices},
        {Item::steadyStates,
         "УСТОЙЧИВЫЕ СОСТОЯНИЯ",
         "RT РОДНОГО БЕГА пережидает мигания и не включается в бою. Выкл. — как раньше.",
         {}},
        {Item::combatResponsive,
         "ОТЗЫВЧИВОСТЬ В БОЮ",
         "В бою: без БЕГА SPIDY и переноса, без RT, A прыгает сразу. Выкл. — как раньше.",
         {}},
        {Item::spidyRunJump,
         "ПРЫЖОК В БЕГЕ SPIDY",
         "A в БЕГЕ SPIDY или переносе с приземления прыгает сразу, сохраняя скорость.",
         {}},
        {Item::forearmAimLimit, "ПРЕДЕЛ ПРИЦЕЛА ПРЕДПЛЕЧЬЯ",
         "Насколько ПРЕДПЛЕЧЬЕ МОДЕЛИ и СТРЕЛЬБА С ЗАПЯСТИЙ уводят с линии контроллера.", forearmAimLimitChoices},
        {Item::palmShooters,
         "СТРЕЛЬБА С ЛАДОНЕЙ",
         "Добавляет четверть оборота в сторону ладони к выбранному направлению паутины.",
         {}},
        {Item::airFists,
         "КУЛАКИ В ВОЗДУХЕ",
         "Быстрая рука сжимается в кулак, даже если бить некого. Выкл.: только у врагов.",
         {}},
        // The launcher's Enemy types, not in the game's tab (its screen is Movement, next to the other combat
        // rows). Before the realistic flips' rows, which come last, so that the numbers of the rows before it
        // stay as they were.
        {Item::enemyTypes,
         "ТИПЫ ВРАГОВ",
         "Блокирующие враги блокируют ваши удары, пока их не заплести или не оглушить.",
         {},
         Place::launcher},
        // The first-time setup's own rows (November 22), on the VR SETUP screen: before the realistic flips'
        // rows too, the rows before them keeping their numbers.
        {Item::playStyle, "СТИЛЬ ИГРЫ",
         "Аркада: лёгкая. Баланс: реальные верёвки. Про: тяжёлая, без паутины в воздухе.", playStyleChoices},
        {Item::cutscenes, "КАТ-СЦЕНЫ", "От первого лица: сцены идут вокруг вас, изнутри головы героя.",
         cutsceneChoices},
        {Item::comfortVignette, "ВИНЬЕТКА КОМФОРТА",
         "Затемняет края обзора при раскачке, падении и повороте. Облегчает укачивание.", levelChoices},
        {Item::realisticFlips,
         "РЕАЛИСТИЧНЫЕ ПЕРЕВОРОТЫ",
         "Вращение по инерции от рук и паутины. ПЕРЕВОРОТЫ дают руление левым стиком.",
         {}},
        {Item::automaticStrength, "СИЛА ВРАЩЕНИЯ",
         "Насколько сильно тело следует за направлением паутины. Курс остаётся свободным.", automaticStrengthChoices},
        {Item::automaticSpeed, "МАКС. СКОРОСТЬ ВРАЩЕНИЯ",
         "Максимальная скорость автовращения, включая перевороты при отпускании.", automaticSpeedChoices},
        {Item::automaticMinimumSpeed, "МИН. СКОРОСТЬ ПОЛЁТА",
         "Начинать автоматическое вращение только выше этой скорости.", automaticMinimumChoices, Place::launcher},
        {Item::automaticReleaseFlip,
         "ИНЕРЦИЯ РАСКАЧКИ",
         "Сохранять орбитальную инерцию при отпускании последней паутины. Без переворота.",
         {}},
        {Item::automaticResponse, "ОТКЛИК ВРАЩЕНИЯ",
         "Дольше отклик — мягче разгон и торможение.", automaticResponseChoices,
         Place::launcher},
        {Item::automaticHandStrength, "ИНЕРЦИЯ РУК",
         "Насколько движение рук меняет ваш угловой момент в воздухе.", automaticHandStrengthChoices},
        {Item::automaticFalloff, "УГЛОВОЕ СОПРОТИВЛЕНИЕ", "Как быстро вращение замедляется без новых движений рук и паутины.",
         automaticFalloffChoices, Place::launcher},
        {Item::automaticHandThreshold, "МИН. СКОРОСТЬ РУК",
         "Игнорировать движения рук медленнее этого. Быстрые жесты добавляют инерцию.",
         automaticHandThresholdChoices, Place::launcher},
        {Item::automaticAirBrake,
         "ТОРМОЗ ВРАЩЕНИЯ В ВОЗДУХЕ",
         "Нажмите A в воздухе, чтобы остановить инерцию и плавно выпрямиться.",
         {}},
        {Item::automaticCombat,
         "ПЕРЕВОРОТЫ В БОЮ",
         "Выкл.: рядом с врагами руки и паутина перестают вращать вас, и вы выпрямляетесь.",
         {}},
    }};
    return all;
}
const Row* rowFor(Item item) {
    if (item == Item::none)
        return nullptr;
    for (const auto& row : rows())
        if (row.item == item)
            return &row;
    return nullptr;
}
const std::array<Screen, categoryCount>& screens() {
    // VR SETUP is also the first-time setup (game_menu's beginSetup): the choices to make before the first
    // swing, the body's calibration last, as it follows them.
    static constexpr Item setup[] = {
        Item::playStyle, Item::webButton, Item::comfortVignette, Item::smoothTurn, Item::snapTurn,
        Item::seated,    Item::height,    Item::cutscenes,       Item::calibrate,
    };
    static constexpr Item webs[] = {
        Item::webStyle, Item::aimMarkers, Item::airWebs,
        Item::smartAnchor, Item::webRange, Item::webSpeed, Item::eyeAim,
        Item::webAimSource, Item::forearmBlend, Item::forearmAimLimit, Item::wristShooters,
        Item::palmShooters, Item::webAngle, Item::webTie, Item::webLines,
    };
    static constexpr Item swinging[] = {
        Item::swingSpeed, Item::weight, Item::elasticWeb, Item::softRelease,
        Item::swingAssist, Item::webSlingshot, Item::airSlingshot, Item::slingshotSpeed,
        Item::betterClimbing, Item::singleHandYankStrength, Item::twoHandZip, Item::ropeSteering,
    };
    static constexpr Item movement[] = {
        Item::nativeRun,     Item::nativeRunAt,          Item::runCurve,          Item::steadyStates,
        Item::spidyRun,      Item::spidyRunFromStanding, Item::spidyRunJump,      Item::momentumLeap,
        Item::earlyJump,     Item::softLanding,          Item::webLandingSmooth,  Item::webLandingImpact,
        Item::handClimb,     Item::joystickRunCamera,    Item::wallRunCameraTilt, Item::combatResponsive,
        Item::combatVisuals, Item::halfPunchDamage,      Item::airFists,          Item::enemyTypes,
        Item::runLogs,
    };
    static constexpr Item flips[] = {
        Item::realisticFlips, Item::flips, Item::controlledFlips, Item::flipSpeed,
        Item::automaticStrength, Item::automaticSpeed, Item::automaticMinimumSpeed, Item::automaticReleaseFlip,
        Item::automaticResponse, Item::automaticHandStrength, Item::automaticFalloff, Item::automaticHandThreshold,
        Item::automaticAirBrake, Item::automaticCombat, Item::dodgeTumble, Item::flipReprojection,
    };
    static constexpr Item feedback[] = {
        Item::haptics, Item::reelHaptics, Item::swingHaptics, Item::bodyHaptics,
        Item::hapticWebs, Item::hapticWind, Item::hapticCombat, Item::hapticMovement,
        Item::blowSounds, Item::pcMedia,
    };
    static constexpr Item display[] = {
        Item::screenSize, Item::screenDepth, Item::hud, Item::steadyHud,
        Item::uiStyle, Item::nearClip, Item::recordingFov, Item::recordingSmoothing,
    };
    static const std::array<Screen, categoryCount> all{{
        {"Настройка", "НАСТРОЙКА VR", setup},
        {"Паутина", "ПАУТИНА VR", webs},
        {"Раскачка", "РАСКАЧКА VR", swinging},
        {"Движение", "ДВИЖЕНИЕ VR", movement},
        {"Перевороты", "ПЕРЕВОРОТЫ VR", flips},
        {"Тактильная отдача", "ТАКТИЛЬНАЯ ОТДАЧА VR", feedback},
        {"Экран", "ЭКРАН VR", display},
    }};
    return all;
}
const char* inactiveReason(Item item, const Values& v) {
    switch (item) {
    case Item::snapTurn:
        return v.smoothTurn > 0 ? "Выключите «Плавный поворот», чтобы использовать «Поворот рывками»." : nullptr;
    case Item::smartAnchor:
        return v.airWebs ? "Выключите «Паутина держится в воздухе», чтобы использовать «Умный якорь»." : nullptr;
    case Item::wristShooters:
        return v.webAimSource == 1 ? "Прицел паутины уже следует за предплечьем модели." : nullptr;
    case Item::forearmBlend:
        return v.webAimSource != 1 ? "Выберите «Предплечье модели» в прицеле паутины, чтобы настроить смешивание." : nullptr;
    case Item::forearmAimLimit:
        return v.webAimSource != 1 && !v.wristShooters ? "Сначала включите «Предплечье модели» или «Стрельбу с запястий»." : nullptr;
    case Item::slingshotSpeed:
        return !v.webSlingshot && !v.airSlingshot ? "Сначала включите «Паутинную рогатку» или «Воздушную рогатку»." : nullptr;
    case Item::nativeRunAt:
    case Item::steadyStates:
        return !v.nativeRun ? "Сначала включите «Родной бег»." : nullptr;
    case Item::spidyRunFromStanding:
        return !v.spidyRun ? "Сначала включите «Бег Spidy»." : nullptr;
    case Item::spidyRunJump:
        return !v.spidyRun && !v.webLandingSmooth ? "Сначала включите «Бег Spidy» или «Мягкое приземление на паутине»." : nullptr;
    case Item::webLandingImpact:
        return !v.webLandingSmooth ? "Сначала включите «Мягкое приземление на паутине»." : nullptr;
    case Item::controlledFlips:
        return v.realisticFlips ? "«Реалистичные перевороты» важнее «Управляемых переворотов»." : nullptr;
    case Item::flips:
        return v.controlledFlips && !v.realisticFlips ? "«Управляемые перевороты» важнее базовых «Переворотов»." : nullptr;
    case Item::flipSpeed:
        return !v.flips && (!v.controlledFlips || v.realisticFlips) ? "Включите перевороты стиком, чтобы использовать «Скорость переворота»." : nullptr;
    case Item::automaticStrength:
    case Item::automaticSpeed:
    case Item::automaticMinimumSpeed:
    case Item::automaticReleaseFlip:
    case Item::automaticResponse:
    case Item::automaticHandStrength:
    case Item::automaticFalloff:
    case Item::automaticHandThreshold:
    case Item::automaticAirBrake:
    case Item::automaticCombat:
        return !v.realisticFlips ? "Сначала включите «Реалистичные перевороты»." : nullptr;
    case Item::reelHaptics:
    case Item::swingHaptics:
        return v.haptics == 0 ? "Сначала поднимите «Вибрацию контроллеров» выше нуля." : nullptr;
    case Item::hapticWebs:
    case Item::hapticWind:
    case Item::hapticCombat:
    case Item::hapticMovement:
        return v.bodyHaptics == 0 ? "Сначала поднимите «Тактильный костюм» выше нуля." : nullptr;
    case Item::steadyHud:
        return v.hud == 0 ? "Сначала включите HUD." : nullptr;
    case Item::recordingSmoothing:
        return v.recordingFov == 0 ? "Сначала включите «Поле зрения записи»." : nullptr;
    default:
        return nullptr;
    }
}
Values resetCategory(Category category, Values v) {
    const auto index = static_cast<size_t>(category);
    if (index >= categoryCount)
        return v;
    for (Item item : screens()[index].items)
        if (const Row* row = rowFor(item); row && row->place == Place::tab)
            choose(item, defaultChoice(item), v);
    return v;
}
int choice(Item item, const Values& v) {
    if (item == Item::playStyle) {
        const int preset = presetOf(v);
        return preset < 0 ? static_cast<int>(presetCount) : preset;
    }
    if (const bool* on = switchOf(item, v))
        return *on ? 1 : 0;
    const auto s = steps(item);
    if (s.empty())
        return 0;
    const float value = numberOf(item, v);
    int best = 0;
    for (int i = 1; i < static_cast<int>(s.size()); ++i)
        if (std::abs(static_cast<float>(s[i]) - value) < std::abs(static_cast<float>(s[best]) - value))
            best = i;
    return best;
}
bool choose(Item item, int index, Values& v) {
    // A preset sets every gameplay setting; CUSTOM is no values of its own.
    if (item == Item::playStyle) {
        if (index < 0 || index >= static_cast<int>(presetCount))
            return false;
        const Values before = v;
        v = withPreset(v, static_cast<size_t>(index));
        return !(v == before);
    }
    if (bool* on = switchOf(item, v)) {
        if (index != 0 && index != 1)
            return false;
        const bool was = *on;
        *on = index == 1;
        return *on != was;
    }
    const auto s = steps(item);
    if (index < 0 || index >= static_cast<int>(s.size()))
        return false;
    const Values before = v;
    switch (item) {
    case Item::swingSpeed:
        v.swingSpeed = static_cast<float>(s[index]);
        break;
    case Item::snapTurn:
        v.snapTurn = s[index];
        break;
    case Item::smoothTurn:
        v.smoothTurn = s[index];
        break;
    case Item::haptics:
        v.haptics = s[index];
        break;
    case Item::bodyHaptics:
        v.bodyHaptics = s[index];
        break;
    case Item::screenSize:
        v.screenSize = s[index];
        break;
    case Item::weight:
        v.weight = s[index];
        break;
    case Item::hud:
        v.hud = s[index];
        break;
    case Item::flipSpeed:
        v.flipSpeed = s[index];
        break;
    case Item::screenDepth:
        v.screenDepth = s[index];
        break;
    case Item::elasticWeb:
        v.elasticWeb = s[index];
        break;
    case Item::softRelease:
        v.softRelease = s[index];
        break;
    case Item::comfortVignette:
        v.comfortVignette = s[index];
        break;
    case Item::slingshotSpeed:
        v.slingshotSpeed = s[index];
        break;
    case Item::recordingSmoothing:
        v.recordingSmoothing = s[index];
        break;
    case Item::webRange:
        v.webRange = s[index];
        break;
    case Item::webSpeed:
        v.webSpeed = s[index];
        break;
    case Item::singleHandYankStrength:
        v.singleHandYankPercent = s[index];
        break;
    case Item::webAngle:
        v.webAngle = s[index];
        break;
    case Item::dodgeTumble:
        v.dodgeTumble = s[index];
        break;
    case Item::earlyJump:
        v.earlyJump = s[index];
        break;
    case Item::webAimSource:
        v.webAimSource = s[index];
        break;
    case Item::forearmBlend:
        v.forearmBlend = s[index];
        break;
    case Item::forearmAimLimit:
        v.forearmAimLimit = s[index];
        break;
    case Item::webLandingImpact:
        v.webLandingImpact = s[index];
        break;
    case Item::nativeRunAt:
        v.nativeRunPercent = s[index];
        break;
    case Item::nearClip:
        v.nearClipMm = s[index];
        break;
    case Item::recordingFov:
        v.recordingFov = s[index];
        break;
    case Item::uiStyle:
        v.uiStyle = s[index];
        break;
    case Item::blowSounds:
        v.blowSounds = s[index];
        break;
    case Item::height:
        v.heightCm = s[index];
        break;
    case Item::eyeAim:
        v.eyeAim = s[index];
        break;
    case Item::automaticStrength:
        v.automaticStrength = s[index];
        break;
    case Item::automaticSpeed:
        v.automaticSpeed = s[index];
        break;
    case Item::automaticMinimumSpeed:
        v.automaticMinimumSpeed = s[index];
        break;
    case Item::automaticResponse:
        v.automaticResponse = s[index];
        break;
    case Item::automaticHandStrength:
        v.automaticHandStrength = s[index];
        break;
    case Item::automaticFalloff:
        v.automaticFalloff = s[index];
        break;
    case Item::automaticHandThreshold:
        v.automaticHandThreshold = s[index];
        break;
    default:
        return false;
    }
    return !(v == before);
}
int defaultChoice(Item item) {
    return choice(item, Values{});
}
namespace {
// The settings tabOnlyText writes: a switch (flag) or a number.
struct TabOnly {
    std::string_view key;
    bool Values::*flag;
    int Values::*number;
};
constexpr TabOnly tabOnly[] = {
    {"controlled_flips", &Values::controlledFlips, nullptr},
    {"near_clip_mm", nullptr, &Values::nearClipMm},
    {"hand_climb", &Values::handClimb, nullptr},
    {"joystick_wall_run_camera", &Values::joystickRunCamera, nullptr},
    {"wall_run_camera_tilt", &Values::wallRunCameraTilt, nullptr},
    {"half_punch_damage", &Values::halfPunchDamage, nullptr},
    {"enemy_types", &Values::enemyTypes, nullptr},
    {"realistic_flips", &Values::realisticFlips, nullptr},
    {"rotation_strength", nullptr, &Values::automaticStrength},
    {"rotation_speed", nullptr, &Values::automaticSpeed},
    {"flight_speed_min", nullptr, &Values::automaticMinimumSpeed},
    {"swing_momentum", &Values::automaticReleaseFlip, nullptr},
    {"rotation_response_ms", nullptr, &Values::automaticResponse},
    {"hand_momentum", nullptr, &Values::automaticHandStrength},
    {"angular_drag_ms", nullptr, &Values::automaticFalloff},
    {"hand_speed_min_cm", nullptr, &Values::automaticHandThreshold},
    {"air_rotation_brake", &Values::automaticAirBrake, nullptr},
    {"flips_in_combat", &Values::automaticCombat, nullptr},
    {"body_haptics_webs", &Values::hapticWebs, nullptr},
    {"body_haptics_wind", &Values::hapticWind, nullptr},
    {"body_haptics_combat", &Values::hapticCombat, nullptr},
    {"body_haptics_movement", &Values::hapticMovement, nullptr},
    {"recording_fov", nullptr, &Values::recordingFov},
    {"ui_style", nullptr, &Values::uiStyle},
    {"combat_visuals", &Values::combatVisuals, nullptr},
    {"blow_sounds", nullptr, &Values::blowSounds},
    {"web_slingshot", &Values::webSlingshot, nullptr},
    {"better_climbing", &Values::betterClimbing, nullptr},
    {"height_cm", nullptr, &Values::heightCm},
    {"seated", &Values::seated, nullptr},
    {"eye_aim", nullptr, &Values::eyeAim},
    {"smart_anchor", &Values::smartAnchor, nullptr},
    {"elastic_web", nullptr, &Values::elasticWeb},
    {"soft_release", nullptr, &Values::softRelease},
    {"swing_assist", &Values::swingAssist, nullptr},
    {"slingshot_speed", nullptr, &Values::slingshotSpeed},
    {"recording_smoothing", nullptr, &Values::recordingSmoothing},
    {"two_hand_zip", &Values::twoHandZip, nullptr},
    {"rope_steering", &Values::ropeSteering, nullptr},
    {"web_range_m", nullptr, &Values::webRange},
    {"web_speed", nullptr, &Values::webSpeed},
    {"flip_reprojection", &Values::flipReprojection, nullptr},
    {"steady_hud", &Values::steadyHud, nullptr},
    {"reel_haptics", &Values::reelHaptics, nullptr},
    {"swing_haptics", &Values::swingHaptics, nullptr},
    {"pc_media", &Values::pcMedia, nullptr},
    {"single_hand_yank_percent", nullptr, &Values::singleHandYankPercent},
    {"web_tie", &Values::webTie, nullptr},
    {"native_run", &Values::nativeRun, nullptr},
    {"air_slingshot", &Values::airSlingshot, nullptr},
    {"web_angle_degrees", nullptr, &Values::webAngle},
    {"wrist_shooters", &Values::wristShooters, nullptr},
    {"dodge_tumble", nullptr, &Values::dodgeTumble},
    {"run_curve", &Values::runCurve, nullptr},
    {"native_run_at_percent", nullptr, &Values::nativeRunPercent},
    {"run_logs", &Values::runLogs, nullptr},
    {"running_leap", &Values::momentumLeap, nullptr},
    {"early_jump", nullptr, &Values::earlyJump},
    {"soft_landing", &Values::softLanding, nullptr},
    {"spidy_run", &Values::spidyRun, nullptr},
    {"spidy_run_from_standing", &Values::spidyRunFromStanding, nullptr},
    {"web_aim_source", nullptr, &Values::webAimSource},
    {"forearm_blend", nullptr, &Values::forearmBlend},
    {"web_landing_smooth", &Values::webLandingSmooth, nullptr},
    {"web_landing_impact_speed", nullptr, &Values::webLandingImpact},
    {"steady_states", &Values::steadyStates, nullptr},
    {"combat_responsive", &Values::combatResponsive, nullptr},
    {"spidy_run_jump", &Values::spidyRunJump, nullptr},
    {"forearm_aim_limit", nullptr, &Values::forearmAimLimit},
    {"palm_shooters", &Values::palmShooters, nullptr},
    {"web_lines", &Values::webLines, nullptr},
    {"air_fists", &Values::airFists, nullptr},
    {"comfort_vignette", nullptr, &Values::comfortVignette},
};
} // namespace
std::string tabOnlyText(const Values& v) {
    std::string text;
    for (const auto& s : tabOnly) {
        const int value = s.flag ? (v.*s.flag ? 1 : 0) : v.*s.number;
        text.append(s.key).append("=").append(std::to_string(value)).append("\n");
    }
    return text;
}
Values withTabOnly(Values v, std::string_view text) {
    while (!text.empty()) {
        const size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        if (!line.empty() && line.back() == '\r')
            line.remove_suffix(1);
        const size_t equals = line.find('=');
        if (equals == std::string_view::npos)
            continue;
        const std::string_view key = line.substr(0, equals), value = line.substr(equals + 1);
        int number{};
        const auto [rest, error] = std::from_chars(value.data(), value.data() + value.size(), number);
        if (error != std::errc{} || rest != value.data() + value.size())
            continue;
        for (const auto& s : tabOnly)
            if (key == s.key) {
                if (s.flag)
                    v.*s.flag = number != 0;
                else
                    v.*s.number = number;
            }
    }
    return sanitized(v);
}
namespace {
// The presets' settings that launcher.ini keeps rather than spidy_vr.ini (launcher_profile.hpp's
// launcherOption lines): the swing speed, a float here, apart.
constexpr TabOnly launcherKept[] = {
    {"arcade_webs", &Values::arcadeWebs, nullptr}, {"aim_markers", &Values::aimMarkers, nullptr},
    {"air_webs", &Values::airWebs, nullptr},       {"flips", &Values::flips, nullptr},
    {"weight", nullptr, &Values::weight},          {"flip_speed", nullptr, &Values::flipSpeed},
};
constexpr std::string_view swingSpeedKey = "swing_speed";
const TabOnly* keyed(std::string_view key) {
    for (const auto& s : tabOnly)
        if (s.key == key)
            return &s;
    for (const auto& s : launcherKept)
        if (s.key == key)
            return &s;
    return nullptr;
}
} // namespace
bool presetKnows(std::string_view key) {
    return key == swingSpeedKey || keyed(key) != nullptr;
}
Values withPreset(Values v, size_t preset) {
    if (preset >= presetCount)
        return v;
    for (const auto& setting : gameplayPresetSettings) {
        const int value = setting.values[preset];
        if (setting.key == swingSpeedKey)
            v.swingSpeed = static_cast<float>(value);
        else if (const TabOnly* s = keyed(setting.key); s && s->flag)
            v.*s->flag = value != 0;
        else if (s)
            v.*s->number = value;
    }
    return sanitized(v);
}
int presetOf(const Values& v) {
    for (size_t preset = 0; preset < presetCount; ++preset) {
        bool all = true;
        for (const auto& setting : gameplayPresetSettings) {
            const int value = setting.values[preset];
            const TabOnly* s = keyed(setting.key);
            const bool same = setting.key == swingSpeedKey ? std::lround(v.swingSpeed) == value
                              : !s                         ? true
                              : s->flag                    ? (v.*s->flag) == (value != 0)
                                                           : v.*s->number == value;
            if (!same) {
                all = false;
                break;
            }
        }
        if (all)
            return static_cast<int>(preset);
    }
    return -1;
}
} // namespace spidy::vr_settings
