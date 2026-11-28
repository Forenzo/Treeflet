#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <utility>
#include <vector>

namespace touchink {
using std::size_t;
using Bytes = std::vector<uint8_t>;
constexpr int width = 800, height = 500;
constexpr size_t max_strokes = 2048, max_points = 100000;
struct Point { int x, y; };
struct Stroke {
    uint32_t rgb = 0x173b75;
    int thickness = 3;
    std::vector<Point> points;
    uint8_t opacity = 255;
};
constexpr uint32_t highlighter_rgb = 0xffd43b;
constexpr int highlighter_width = 18;
constexpr uint8_t highlighter_opacity = 100;
struct Drawing : std::vector<Stroke> {
    using std::vector<Stroke>::vector;
    int paper_width = width, paper_height = height;
};
constexpr int min_dimension = 100, max_dimension = 1600;
inline bool ValidPaper(int w, int h) {
    return w >= min_dimension && h >= min_dimension &&
           w <= max_dimension && h <= max_dimension && w * h <= 1600000;
}
inline bool ResizePaper(Drawing &d, int w, int h) {
    if (!ValidPaper(w, h)) return false;
    for (const auto &s : d)
        for (const auto &p : s.points)
            if (p.x < 0 || p.y < 0 || p.x >= w || p.y >= h) return false;
    d.paper_width = w;
    d.paper_height = h;
    return true;
}

inline void Put32(Bytes &out, uint32_t value) {
    for (int shift : {24, 16, 8, 0}) out.push_back(static_cast<uint8_t>(value >> shift));
}
inline uint32_t Get32(const Bytes &b, size_t pos) {
    uint32_t v = 0;
    for (size_t i = 0; i < 4; ++i) v = (v << 8) | b[pos + i];
    return v;
}
inline uint32_t Crc(const Bytes &b, size_t pos, size_t n) {
    uint32_t crc = 0xffffffffU;
    for (size_t i = 0; i < n; ++i) {
        crc ^= b[pos + i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320U : 0U);
    }
    return crc ^ 0xffffffffU;
}
inline size_t PointCount(const Drawing &d) {
    size_t n = 0;
    for (const auto &s : d) n += s.points.size();
    return n;
}
inline Bytes Encode(const Drawing &d) {
    if (d.size() > max_strokes || PointCount(d) > max_points ||
        !ValidPaper(d.paper_width, d.paper_height)) return {};
    Bytes b;
    bool translucent = std::any_of(d.begin(), d.end(),
                                   [](const Stroke &s) { return s.opacity != 255; });
    uint32_t version = translucent ? 3 :
                       d.paper_width == width && d.paper_height == height ? 1 : 2;
    Put32(b, version);
    Put32(b, static_cast<uint32_t>(d.size()));
    if (version >= 2) { Put32(b, d.paper_width); Put32(b, d.paper_height); }
    for (const auto &s : d) {
        if (s.points.empty() || s.thickness < 1 || s.thickness > 32 ||
            s.rgb > 0xffffff || s.opacity == 0) return {};
        Put32(b, version == 3 ? (static_cast<uint32_t>(s.opacity) << 24) | s.rgb : s.rgb);
        Put32(b, s.thickness);
        Put32(b, static_cast<uint32_t>(s.points.size()));
        for (const auto &p : s.points) {
            if (p.x < 0 || p.x >= d.paper_width || p.y < 0 || p.y >= d.paper_height) return {};
            Put32(b, p.x);
            Put32(b, p.y);
        }
    }
    return b;
}
inline bool Decode(const Bytes &b, Drawing &out) {
    if (b.size() < 8 || Get32(b, 4) > max_strokes) return false;
    auto version = Get32(b, 0);
    if (version < 1 || version > 3) return false;
    Drawing decoded;
    size_t pos = 8, total = 0;
    if (version >= 2) {
        if (b.size() < 16) return false;
        auto w = Get32(b, 8), h = Get32(b, 12);
        if (w > max_dimension || h > max_dimension ||
            !ValidPaper(static_cast<int>(w), static_cast<int>(h))) return false;
        decoded.paper_width = static_cast<int>(w);
        decoded.paper_height = static_cast<int>(h);
        pos = 16;
    }
    for (uint32_t i = 0; i < Get32(b, 4); ++i) {
        if (b.size() - pos < 12) return false;
        Stroke s;
        s.rgb = Get32(b, pos);
        if (version == 3) {
            s.opacity = static_cast<uint8_t>(s.rgb >> 24);
            s.rgb &= 0xffffff;
            if (s.opacity == 0) return false;
        }
        auto thick = Get32(b, pos + 4), count = Get32(b, pos + 8);
        pos += 12;
        if (s.rgb > 0xffffff || thick < 1 || thick > 32 || count == 0 ||
            count > max_points - total || count > (b.size() - pos) / 8) return false;
        s.thickness = static_cast<int>(thick);
        total += count;
        for (uint32_t j = 0; j < count; ++j) {
            auto x = Get32(b, pos), y = Get32(b, pos + 4);
            if (x >= static_cast<uint32_t>(decoded.paper_width) ||
                y >= static_cast<uint32_t>(decoded.paper_height)) return false;
            s.points.push_back({static_cast<int>(x), static_cast<int>(y)});
            pos += 8;
        }
        decoded.push_back(std::move(s));
    }
    if (pos != b.size()) return false;
    out = std::move(decoded);
    return true;
}
constexpr std::array<uint8_t, 8> signature = {137, 80, 78, 71, 13, 10, 26, 10};
constexpr std::array<uint8_t, 4> ink_type = {'t','s','I','K'};
constexpr std::array<uint8_t, 4> end_type = {'I','E','N','D'};
inline bool IsPng(const Bytes &b) {
    return b.size() >= 8 && std::equal(signature.begin(), signature.end(), b.begin());
}
inline bool IsType(const Bytes &b, size_t pos, const std::array<uint8_t, 4> &type) {
    return std::equal(type.begin(), type.end(), b.begin() + pos);
}
// Private ancillary PNG chunk. Uppercase final letter means unsafe to copy if an
// image editor changes the pixels. Stock viewers can ignore the chunk.
inline bool Embed(Bytes &png, const Drawing &drawing) {
    auto payload = Encode(drawing);
    if (payload.empty() || !IsPng(png)) return false;
    for (size_t pos = 8; png.size() - pos >= 12;) {
        size_t n = Get32(png, pos);
        if (n > png.size() - pos - 12) return false;
        if (IsType(png, pos + 4, ink_type)) return false;
        if (IsType(png, pos + 4, end_type)) {
            if (n != 0) return false;
            Bytes chunk;
            Put32(chunk, static_cast<uint32_t>(payload.size()));
            chunk.insert(chunk.end(), ink_type.begin(), ink_type.end());
            chunk.insert(chunk.end(), payload.begin(), payload.end());
            Put32(chunk, Crc(chunk, 4, chunk.size() - 4));
            png.insert(png.begin() + pos, chunk.begin(), chunk.end());
            return true;
        }
        pos += n + 12;
    }
    return false;
}
// Detect ink even if its payload version is newer or its CRC is damaged.
inline bool ContainsInkChunk(const Bytes &png) {
    if (!IsPng(png)) return false;
    for (size_t pos = 8; png.size() - pos >= 12;) {
        size_t n = Get32(png, pos);
        if (IsType(png, pos + 4, ink_type)) return true;
        if (n > png.size() - pos - 12 || IsType(png, pos + 4, end_type)) return false;
        pos += n + 12;
    }
    return false;
}
inline bool Extract(const Bytes &png, Drawing &out) {
    if (!IsPng(png)) return false;
    for (size_t pos = 8; png.size() - pos >= 12;) {
        size_t n = Get32(png, pos);
        if (n > png.size() - pos - 12) return false;
        if (IsType(png, pos + 4, ink_type)) {
            if (n > 16 + 12 * max_strokes + 8 * max_points ||
                Crc(png, pos + 4, n + 4) != Get32(png, pos + 8 + n)) return false;
            return Decode(Bytes(png.begin() + pos + 8, png.begin() + pos + 8 + n), out);
        }
        if (IsType(png, pos + 4, end_type)) return false;
        pos += n + 12;
    }
    return false;
}
inline double DistanceSquared(Point p, Point a, Point b) {
    double dx = b.x - a.x, dy = b.y - a.y;
    double len = dx * dx + dy * dy;
    double t = len > 0 ? std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/len, 0.0, 1.0) : 0.0;
    double x = p.x - (a.x+t*dx), y = p.y - (a.y+t*dy);
    return x*x+y*y;
}
inline bool Hits(const Stroke &s, Point p) {
    double r = 12.0 + s.thickness / 2.0;
    for (size_t i = 0; i < s.points.size(); ++i)
        if (DistanceSquared(p, s.points[i], s.points[i ? i-1 : i]) <= r*r) return true;
    return false;
}
}
