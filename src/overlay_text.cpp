#include "spidy/overlay_text.hpp"
#include <algorithm>
#include <cstdint>

namespace spidy {
namespace {
// A glyph in half units of a cell 4 wide and 6 tall (the capital height):
// its width, and its strokes, each a run of points of two characters, x
// (0-8) then y (hex, 0-c), the runs separated by spaces. Corners are cut at
// 45 degrees instead of rounded, so every stroke is a straight bar.
struct Glyph {
    char32_t c;
    unsigned char width;
    const char* strokes;
};
constexpr Glyph glyphs[] = {
    {'A', 8, "000a2c6c8a80 0585"},
    {'B', 8, "0666848260000c6c8a8866"},
    {'C', 8, "826020020a2c6c8a"},
    {'D', 8, "000c5c89835000"},
    {'E', 8, "80000c8c 0666"},
    {'F', 8, "000c8c 0666"},
    {'G', 8, "8a6c2c0a022060828545"},
    {'H', 8, "000c 808c 0686"},
    {'I', 4, "0040 202c 0c4c"},
    {'J', 8, "4c8c8260200204"},
    {'K', 8, "000c 8c04 3780"},
    {'L', 8, "0c0080"},
    {'M', 8, "000c468c80"},
    {'N', 8, "000c808c"},
    {'O', 8, "2060828a6c2c0a0220"},
    {'P', 8, "000c6c8a886606"},
    {'Q', 8, "2060828a6c2c0a0220 5380"},
    {'R', 8, "000c6c8a886606 4680"},
    {'S', 8, "02206082846626080a2c6c8a"},
    {'T', 8, "0c8c 4c40"},
    {'U', 8, "0c022060828c"},
    {'V', 8, "0c408c"},
    {'W', 8, "0c2047608c"},
    {'X', 8, "008c 0c80"},
    {'Y', 8, "0c468c 4640"},
    {'Z', 8, "0c8c0080"},
    {U'А', 8, "000a2c6c8a80 0585"},
    {U'Б', 8, "0c8c00 066684826000"},
    {U'В', 8, "0666848260000c6c8a8866"},
    {U'Г', 8, "000c8c"},
    {U'Д', 10, "a202 000a 8a88 a080 0800"},
    {U'Е', 8, "80000c8c 0666"},
    {U'Ё', 8, "80000c8c 0666 2a2c 6a6c"},
    {U'Ж', 12, "606c 000c 0c6c c0c0 c6cc 066c"},
    {U'З', 8, "0a2c6c8a886636 668482602002"},
    {U'И', 8, "000c 808c 0c80"},
    {U'Й', 8, "000c 808c 0c80 2a8c"},
    {U'К', 8, "000c 8c04 3780"},
    {U'Л', 8, "0002408c"},
    {U'М', 8, "000c468c80"},
    {U'Н', 8, "000c 808c 0686"},
    {U'О', 8, "2060828a6c2c0a0220"},
    {U'П', 8, "000c8c80"},
    {U'Р', 8, "000c6c8a886606"},
    {U'С', 8, "826020020a2c6c8a"},
    {U'Т', 8, "0c8c 4c40"},
    {U'У', 8, "0c45 8c60"},
    {U'Ф', 10, "5060 0a2c4c6a8a6c4c2c0a022040608a"},
    {U'Х', 8, "008c 0c80"},
    {U'Ц', 10, "0c00808a a000 a2a0"},
    {U'Ч', 8, "0c06868c"},
    {U'Ш', 10, "0c004040808c"},
    {U'Щ', 12, "0c004040808a a000 a2a0"},
    {U'Ъ', 10, "2c6c 40648686846240"},
    {U'Ы', 12, "000c 0666848260 0c0c"},
    {U'Ь', 8, "000c 0666848260"},
    {U'Э', 8, "022060828466 0686 668482602002"},
    {U'Ю', 12, "000c 0666 6082a4c6a6846040 6c66"},
    {U'Я', 8, "800c0688462c0a 4600"},
    // A zero is slashed, unlike the letter O.
    {'0', 8, "2060828a6c2c0a0220 0a82"},
    {'1', 6, "2a4c40 2060"},
    {'2', 8, "0a2c6c8a880080"},
    {'3', 8, "0a2c6c8a886636 668482602002"},
    {'4', 8, "606c0383"},
    {'5', 8, "8c0c07678582602002"},
    {'6', 8, "8a6c2c0a02206082856707"},
    {'7', 8, "0c8c30"},
    {'8', 8, "26080a2c6c8a88662604022060828466"},
    {'9', 8, "022060828a6c2c0a072585"},
    {'.', 2, "1011"},
    {',', 2, "1200"},
    {':', 2, "1112 1718"},
    {'-', 8, "1676"},
    {'\'', 2, "1c19"},
    {'%', 8, "008c 0c2c2a0a0c 6282806062"},
    {'/', 8, "008c"},
    {'(', 4, "3c1a1230"},
    {')', 4, "1c3a3210"},
    {'!', 2, "1c14 1110"},
    {'?', 8, "0a2c6c8a884543 4140"},
    {'+', 8, "424a 0686"},
    {'=', 8, "0484 0888"},
    {'<', 8, "8c0680"},
    {'>', 8, "0c8600"},
};
constexpr unsigned char spaceWidth = 4, spacing = 3; // half units
char32_t upper(char32_t c) {
    if (c >= U'a' && c <= U'z') return c - U'a' + U'A';
    if (c >= U'а' && c <= U'я') return c - U'а' + U'А';
    if (c == U'ё') return U'Ё';
    return c;
}
const Glyph* glyph(char32_t c) {
    c = upper(c);
    for (const auto& g : glyphs)
        if (g.c == c)
            return &g;
    return nullptr;
}
size_t decodeUtf8(std::string_view text, size_t i, char32_t& out) {
    const unsigned char c = static_cast<unsigned char>(text[i]);
    if (c < 0x80) { out = c; return 1; }
    if ((c >> 5) == 0x6 && i + 1 < text.size()) {
        out = ((c & 0x1f) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3f); return 2;
    }
    if ((c >> 4) == 0xe && i + 2 < text.size()) {
        out = ((c & 0x0f) << 12) | ((static_cast<unsigned char>(text[i + 1]) & 0x3f) << 6) |
              (static_cast<unsigned char>(text[i + 2]) & 0x3f); return 3;
    }
    if ((c >> 3) == 0x1e && i + 3 < text.size()) {
        out = ((c & 0x07) << 18) | ((static_cast<unsigned char>(text[i + 1]) & 0x3f) << 12) |
              ((static_cast<unsigned char>(text[i + 2]) & 0x3f) << 6) |
              (static_cast<unsigned char>(text[i + 3]) & 0x3f); return 4;
    }
    out = c; return 1;
}
float hexDigit(char c) {
    return static_cast<float>(c <= '9' ? c - '0' : c - 'a' + 10);
}
void bar(std::vector<Vertex>& out, Vec3 p, Vec3 q, Vec3 normal, float half, Vec3 color) {
    const Vec3 along = normalized(q - p) * half, side = normalized(cross(normal, q - p)) * half;
    if (length(along) < half * .5f)
        return;
    // Squared off half the width past each end, so two bars close a corner.
    const Vertex a{p - along - side, color}, b{q + along - side, color}, c{q + along + side, color},
        d{p - along + side, color};
    out.insert(out.end(), {a, b, c, a, c, d});
}
// The same bar with its sides fading out across `soft`.
void softBar(std::vector<Vertex>& out, Vec3 p, Vec3 q, Vec3 normal, float half, Vec3 color, float soft) {
    const Vec3 along = normalized(q - p) * half, side = normalized(cross(normal, q - p));
    if (length(along) < half * .5f)
        return;
    const float across[4] = {-half - soft, -half, half, half + soft}, alpha[4] = {0, 1, 1, 0};
    for (int i = 0; i < 3; ++i) {
        const Vertex a{p - along + side * across[i], color, alpha[i]};
        const Vertex b{q + along + side * across[i], color, alpha[i]};
        const Vertex c{q + along + side * across[i + 1], color, alpha[i + 1]};
        const Vertex d{p - along + side * across[i + 1], color, alpha[i + 1]};
        out.insert(out.end(), {a, b, c, a, c, d});
    }
}
// A round stroke's two parts. Its length from p to q, with no ends of its
// own, fading out across `soft` at either side...
void stroke(std::vector<Vertex>& out, Vec3 p, Vec3 q, Vec3 normal, float half, Vec3 color, float soft) {
    if (length(q - p) < half * 1e-3f)
        return;
    const Vec3 side = normalized(cross(normal, q - p));
    const float across[4] = {-half - soft, -half, half, half + soft}, alpha[4] = {0, 1, 1, 0};
    for (int i = soft > 0 ? 0 : 1; i < (soft > 0 ? 3 : 2); ++i) {
        const Vertex a{p + side * across[i], color, alpha[i]}, b{q + side * across[i], color, alpha[i]},
            c{q + side * across[i + 1], color, alpha[i + 1]}, d{p + side * across[i + 1], color, alpha[i + 1]};
        out.insert(out.end(), {a, b, c, a, c, d});
    }
}
// ...and the dot at each of its points, across unit axes a and b.
void dot(std::vector<Vertex>& out, Vec3 centre, Vec3 a, Vec3 b, float radius, Vec3 color, float soft) {
    constexpr int sides = 12;
    constexpr float turn = 6.2831853f / sides;
    for (int i = 0; i < sides; ++i) {
        const Vec3 from = a * std::cos(turn * static_cast<float>(i)) + b * std::sin(turn * static_cast<float>(i));
        const Vec3 to = a * std::cos(turn * static_cast<float>(i + 1)) + b * std::sin(turn * static_cast<float>(i + 1));
        const Vertex p{centre + from * radius, color}, q{centre + to * radius, color};
        out.insert(out.end(), {{centre, color}, p, q});
        if (soft > 0) {
            const Vertex r{centre + to * (radius + soft), color, 0}, s{centre + from * (radius + soft), color, 0};
            out.insert(out.end(), {p, q, r, p, r, s});
        }
    }
}
} // namespace

bool drawable(char c) {
    return glyph(static_cast<char32_t>(static_cast<unsigned char>(c))) != nullptr;
}
bool drawable(char32_t c) {
    return glyph(c) != nullptr;
}
float textWidth(std::string_view text, float height) {
    unsigned halves = 0;
    for (size_t i = 0; i < text.size();) {
        char32_t c = 0;
        i += decodeUtf8(text, i, c);
        const auto* g = glyph(c);
        halves += static_cast<unsigned>((g ? g->width : spaceWidth) + spacing);
    }
    return text.empty() ? 0.f : static_cast<float>(halves - spacing) * height / 12;
}
float fittedHeight(std::string_view text, float height, float width) {
    const float wide = textWidth(text, height);
    return wide > width && wide > 0 ? height * width / wide : height;
}
void appendText(std::vector<Vertex>& out, std::string_view text, Vec3 origin, Vec3 right, Vec3 up,
                const TextStyle& style) {
    const float unit = style.height / 12, half = style.height * style.weight / 2;
    const Vec3 normal = cross(right, up);
    if (!finite(origin) || length(normal) < .5f || !(unit > 0) || !(half > 0))
        return;
    float x = 0;
    for (size_t i = 0; i < text.size();) {
        char32_t c = 0;
        i += decodeUtf8(text, i, c);
        const auto* g = glyph(c);
        if (g) {
            const auto at = [&](const char* point) {
                return origin + right * ((x + hexDigit(point[0])) * unit) + up * (hexDigit(point[1]) * unit);
            };
            for (const char* run = g->strokes; *run;) {
                const char* end = run;
                while (*end && *end != ' ')
                    ++end;
                if (style.round) {
                    const float soft = std::max(style.soft, 0.f);
                    const Vec3 square = normalized(cross(normal, right));
                    for (const char* p = run; p + 1 < end; p += 2) {
                        dot(out, at(p), right, square, half, style.color, soft);
                        if (p + 3 < end)
                            stroke(out, at(p), at(p + 2), normal, half, style.color, soft);
                    }
                    run = *end ? end + 1 : end;
                    continue;
                }
                for (const char* p = run; p + 3 < end; p += 2)
                    if (style.soft > 0)
                        softBar(out, at(p), at(p + 2), normal, half, style.color, style.soft);
                    else
                        bar(out, at(p), at(p + 2), normal, half, style.color);
                run = *end ? end + 1 : end;
            }
        }
        x += static_cast<float>((g ? g->width : spaceWidth) + spacing);
    }
}
} // namespace spidy
