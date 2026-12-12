#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>

namespace TableGeometry {
namespace {
constexpr float epsilon = 0.00001f;
constexpr float pi = 3.14159265f;
constexpr float twoPi = 2.0f * pi;

float clamp01(float value) {
    return std::max(0.f, std::min(1.f, value));
}

// Interpolate along the circular arc from jawA to jawB passing through targetDir.
sf::Vector2f circleArcPoint(const PocketData& pocket, sf::Vector2f targetDir, float fraction) {
    const sf::Vector2f va = pocket.jawA - pocket.centerPosition;
    const sf::Vector2f vb = pocket.jawB - pocket.centerPosition;
    const float a0 = std::atan2(va.y, va.x);
    const float a1 = std::atan2(vb.y, vb.x);
    const float mid = std::atan2(targetDir.y, targetDir.x);

    const float deltaCCW = std::fmod(a1 - a0 + twoPi, twoPi);
    const float midCCW = std::fmod(mid - a0 + twoPi, twoPi);
    const float span = (midCCW <= deltaCCW) ? deltaCCW : (deltaCCW - twoPi);
    const float angle = a0 + span * clamp01(fraction);
    return pocket.centerPosition + sf::Vector2f(std::cos(angle), std::sin(angle)) * pocket.holeRadius;
}

bool clearsPocketJaws(const PocketData& pocket, sf::Vector2f point, float radius) {
    const CushionSegment left{pocket.mouthA, pocket.jawA, {}};
    const CushionSegment right{pocket.mouthB, pocket.jawB, {}};
    const auto a = point - closestPoint(left, point);
    const auto b = point - closestPoint(right, point);
    const float clearance = std::max(0.f, radius - 0.02f);
    return dot(a, a) >= clearance * clearance && dot(b, b) >= clearance * clearance;
}
}

sf::Vector2f unit(sf::Vector2f v) {
    const float length = std::sqrt(dot(v, v));
    return length > epsilon ? v / length : sf::Vector2f();
}

sf::Vector2f closestPoint(const CushionSegment& edge, sf::Vector2f point) {
    const auto axis = edge.end - edge.start;
    const float denom = dot(axis, axis);
    if (denom <= epsilon * epsilon) return edge.start;
    return edge.start + axis * clamp01(dot(point - edge.start, axis) / denom);
}

sf::Vector2f shelfPoint(const PocketData& pocket, float fraction) {
    const float f = clamp01(fraction);
    if (!pocket.isSide) {
        // Corner drop boundary follows the exact circular slate cut facing the playing bed.
        return circleArcPoint(pocket, -pocket.outward, f);
    }

    // Side drop boundary curves gently deeper toward the jaw walls inside the circular throat.
    const float lateral = 2.f * f - 1.f;
    const float depth = pocket.shelfDepth + pocket.shelfCurve * lateral * lateral;
    const float jawDepthA = dot(pocket.jawA - pocket.mouthA, pocket.outward);
    const float jawDepthB = dot(pocket.jawB - pocket.mouthB, pocket.outward);
    const float alongA = jawDepthA > epsilon ? clamp01(depth / jawDepthA) : 0.f;
    const float alongB = jawDepthB > epsilon ? clamp01(depth / jawDepthB) : 0.f;
    const auto a = pocket.mouthA + (pocket.jawA - pocket.mouthA) * alongA;
    const auto b = pocket.mouthB + (pocket.jawB - pocket.mouthB) * alongB;
    return a + (b - a) * f;
}

sf::Vector2f linerPoint(const PocketData& pocket, int step) {
    if (step <= 0) return pocket.jawA;
    if (step >= LINER_STEPS) return pocket.jawB;
    return circleArcPoint(pocket, pocket.outward, static_cast<float>(step) / LINER_STEPS);
}

sf::Vector2f dropCenter(const PocketData& pocket) {
    return shelfPoint(pocket, 0.5f);
}

float shelfDepthAt(const PocketData& pocket, sf::Vector2f point) {
    const auto axis = unit(pocket.mouthB - pocket.mouthA);
    const auto middle = mouthCenter(pocket);
    const float lateral = dot(point - middle, axis);
    auto a = shelfPoint(pocket, 0.f);
    for (int i = 1; i <= SHELF_STEPS; ++i) {
        const auto b = shelfPoint(pocket, static_cast<float>(i) / SHELF_STEPS);
        const float x0 = dot(a - middle, axis);
        const float x1 = dot(b - middle, axis);
        if (lateral <= x1 || i == SHELF_STEPS) {
            const float span = x1 - x0;
            const float t = std::abs(span) > epsilon ? clamp01((lateral - x0) / span) : 0.f;
            return dot(a + (b - a) * t - middle, pocket.outward);
        }
        a = b;
    }
    return pocket.shelfDepth;
}

bool inMouth(const PocketData& pocket, sf::Vector2f point) {
    const auto span = pocket.mouthB - pocket.mouthA;
    const float across = dot(point - pocket.mouthA, span);
    return across >= 0.f && across <= dot(span, span) && dot(point - pocket.mouthA, pocket.outward) >= 0.f;
}

bool isInsideDropZone(const PocketData& pocket, sf::Vector2f point, float radius) {
    if (!inMouth(pocket, point)) return false;
    const float depth = dot(point - mouthCenter(pocket), pocket.outward);
    if (depth < shelfDepthAt(pocket, point) + 0.25f) return false;
    return clearsPocketJaws(pocket, point, radius);
}

bool sweepCushion(const CushionSegment& edge, sf::Vector2f start, sf::Vector2f motion,
                  float radius, float& time, sf::Vector2f& normal) {
    const auto end = start + motion * time;
    if (std::max(start.x, end.x) < std::min(edge.start.x, edge.end.x) - radius ||
        std::min(start.x, end.x) > std::max(edge.start.x, edge.end.x) + radius ||
        std::max(start.y, end.y) < std::min(edge.start.y, edge.end.y) - radius ||
        std::min(start.y, end.y) > std::max(edge.start.y, edge.end.y) + radius) return false;
    const float motionSquared = dot(motion, motion);
    if (motionSquared <= epsilon * epsilon) return false;

    const auto axis = edge.end - edge.start;
    const float axisSquared = dot(axis, axis);
    if (axisSquared <= epsilon * epsilon) return false;
    const float speed = dot(motion, edge.inward);
    bool found = false;
    if (speed < -epsilon) {
        const float depth = dot(start - edge.start, edge.inward);
        const float uStart = dot(start - edge.start, axis) / axisSquared;
        if (depth <= radius && depth >= -radius && uStart >= 0.f && uStart <= 1.f) {
            time = 0.f;
            normal = edge.inward;
            found = true;
        } else {
            const float impact = (radius - depth) / speed;
            const float u = dot(start + motion * impact - edge.start, axis) / axisSquared;
            if (impact >= -epsilon && impact <= time && u >= 0.f && u <= 1.f) {
                time = std::max(0.f, impact);
                normal = edge.inward;
                found = true;
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        const auto endpoint = i == 0 ? edge.start : edge.end;
        const auto relative = start - endpoint;
        const float projection = dot(relative, motion);
        const float offset = dot(relative, relative) - radius * radius;
        if (projection >= 0.f) continue;
        if (offset <= 0.f) {
            const float u = dot(start - edge.start, axis) / axisSquared;
            if ((i == 0 && u >= 0.f) || (i == 1 && u <= 1.f)) continue;
            const auto radial = unit(relative);
            if (dot(motion, radial) >= -epsilon) continue;
            time = 0.f;
            normal = radial;
            found = true;
            continue;
        }
        const float discriminant = projection * projection - motionSquared * offset;
        if (discriminant <= 0.f) continue;
        const float impact = (-projection - std::sqrt(discriminant)) / motionSquared;
        if (impact < -epsilon || impact > time) continue;
        const auto at = start + motion * std::max(0.f, impact);
        const float u = dot(at - edge.start, axis) / axisSquared;
        if ((i == 0 && u >= 0.f) || (i == 1 && u <= 1.f)) continue;
        const auto radial = unit(at - endpoint);
        if (dot(motion, radial) >= -epsilon) continue;
        time = std::max(0.f, impact);
        normal = radial;
        found = true;
    }
    return found;
}

bool sweepDrop(const PocketData& pocket, sf::Vector2f start, sf::Vector2f motion,
               float radius, float& time) {
    if (dot(motion, pocket.outward) <= epsilon) return false;
    const auto middle = mouthCenter(pocket);
    const float jawDepth = std::max(dot(pocket.jawA - middle, pocket.outward),
                                    dot(pocket.jawB - middle, pocket.outward));
    const float maxShelfDepth = std::max(pocket.shelfDepth, jawDepth);
    if (dot(start + motion * time - middle, pocket.outward) < pocket.shelfDepth - 0.05f ||
        dot(start - middle, pocket.outward) > maxShelfDepth + radius) return false;
    const auto halfSpan = pocket.mouthB - middle;
    const auto side = unit(halfSpan);
    const float maxAcross = dot(halfSpan, side);
    const float x0 = dot(start - middle, side);
    const float x1 = x0 + dot(motion, side) * time;
    if (std::min(x0, x1) > maxAcross || std::max(x0, x1) < -maxAcross) return false;

    bool found = false;
    auto a = shelfPoint(pocket, 0.f);
    for (int i = 1; i <= SHELF_STEPS; ++i) {
        const auto b = shelfPoint(pocket, static_cast<float>(i) / SHELF_STEPS);
        const auto edge = b - a;
        const float edgeLenSq = dot(edge, edge);
        if (edgeLenSq <= epsilon * epsilon) {
            a = b;
            continue;
        }
        const auto perp = sf::Vector2f(-edge.y, edge.x);
        const auto outward = dot(perp, pocket.outward) > 0.f ? perp : -perp;
        const float travel = dot(motion, outward);
        if (travel > epsilon) {
            const float depth = dot(start - a, outward);
            const float impact = std::max(0.f, -depth / travel);
            if (impact <= time) {
                const auto point = start + motion * impact;
                const float along = dot(point - a, edge) / edgeLenSq;
                // Koreksi antarbola dapat mendorong pusat sedikit melewati tepi jatuh.
                const bool atEdge = depth <= 0.f || (inMouth(pocket, start) &&
                    dot(start - middle, pocket.outward) >= shelfDepthAt(pocket, start) &&
                    depth <= radius * std::sqrt(dot(outward, outward)));
                if (along >= 0.f && along <= 1.f && atEdge && clearsPocketJaws(pocket, point, radius)) {
                    time = impact;
                    found = true;
                }
            }
        }
        a = b;
    }
    return found;
}
}
