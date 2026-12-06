#pragma once

#include "TrackingMath65.h"

namespace SlingPlacement {
using Tracking65::Matrix;
using Tracking65::Vec;

inline float Dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec Row(const Matrix& m, int row) { return {m.m[row*4], m.m[row*4+1], m.m[row*4+2]}; }

// Match the gameplay aim's projected position in the native reticle viewport.
inline bool Place(const Matrix& gameplay, const Matrix& hud, Vec aim, float mainFov, float hudFov,
                  Vec originalCenter, Vec& delta) {
    if (!Tracking65::rigid(gameplay) || !Tracking65::rigid(hud) ||
        !(mainFov > .1f && mainFov < 2.8f && hudFov > .1f && hudFov < 2.8f)) return false;

    const auto p = Row(gameplay, 3);
    const auto h = Row(hud, 3);
    const Vec ray{aim.x - p.x, aim.y - p.y, aim.z - p.z};
    const Vec center{originalCenter.x - h.x, originalCenter.y - h.y, originalCenter.z - h.z};
    const float depth = Dot(ray, Row(gameplay, 2));
    const float hudDepth = Dot(center, Row(hud, 2));
    if (!(depth > .15f && hudDepth > .005f)) return false;

    const float scale = hudDepth * std::tan(hudFov * .5f) / (depth * std::tan(mainFov * .5f));
    const float x = Dot(ray, Row(gameplay, 0)) * scale;
    const float y = Dot(ray, Row(gameplay, 1)) * scale;
    if (!(std::abs(x) < hudDepth * 3.f && std::abs(y) < hudDepth * 3.f)) return false;

    const auto right = Row(hud, 0);
    const auto up = Row(hud, 1);
    const float dx = x - Dot(center, right);
    const float dy = y - Dot(center, up);
    delta = {right.x * dx + up.x * dy, right.y * dx + up.y * dy, right.z * dx + up.z * dy};
    return true;
}
}
