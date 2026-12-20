#include "ParticleSystem.h"
#include <algorithm>
#include <cmath>

namespace {
float RandUnit() {
    return static_cast<float>(GetRandomValue(0, 1000)) / 1000.0f;
}

float RandRange(float minVal, float maxVal) {
    return minVal + RandUnit() * (maxVal - minVal);
}
} // namespace

ParticleSystem& ParticleSystem::GetInstance() {
    static ParticleSystem instance;
    return instance;
}

ParticleSystem::ParticleSystem() {
    m_particles.reserve(MAX_PARTICLES);
}

void ParticleSystem::Clear() {
    m_particles.clear();
}

void ParticleSystem::PushParticle(const Particle& p) {
    if (m_particles.size() >= MAX_PARTICLES) {
        return;
    }
    m_particles.push_back(p);
}

void ParticleSystem::Update(float dt) {
    const float damp = ExpDampFactor(2.2f, dt);

    for (auto& p : m_particles) {
        if (!p.active) continue;

        p.life -= dt;
        if (p.life <= 0.0f) {
            p.active = false;
            continue;
        }

        p.position.x += p.velocity.x * dt;
        p.position.y += p.velocity.y * dt;
        p.velocity.x *= damp;
        p.velocity.y *= damp;
    }

    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const Particle& p) { return !p.active; }),
        m_particles.end()
    );
}

void ParticleSystem::Draw() const {
    for (const auto& p : m_particles) {
        if (!p.active) continue;

        const float ratio = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        Color c = p.color;
        c.a = static_cast<unsigned char>(c.a * ratio);

        const float currentSize = p.size * (0.35f + 0.65f * ratio);
        if (currentSize > 0.4f) {
            DrawCircleV(p.position, currentSize, c);
        }
    }
}

void ParticleSystem::EmitTrail(Vector2 pos, Vector2 vel, Color color, float size, float life) {
    const float jx = RandRange(-3.0f, 3.0f);
    const float jy = RandRange(-3.0f, 3.0f);
    const Vector2 pVel = { -vel.x * 0.14f + jx * 4.0f, -vel.y * 0.14f + jy * 4.0f };

    PushParticle({ { pos.x + jx, pos.y + jy }, pVel, color, size, life, life, true });
}

void ParticleSystem::EmitBurst(Vector2 pos, int count, Color color, float minSpeed, float maxSpeed, float life) {
    for (int i = 0; i < count; ++i) {
        const float angle = RandRange(0.0f, 2.0f * PI);
        const float speed = RandRange(minSpeed, maxSpeed);
        const Vector2 vel = { std::cos(angle) * speed, std::sin(angle) * speed };
        const float pLife = life * RandRange(0.6f, 1.3f);
        const float size = RandRange(2.0f, 5.5f);

        PushParticle({ pos, vel, color, size, pLife, pLife, true });
    }
}

void ParticleSystem::EmitWoodSplinters(Vector2 pos, int count) {
    constexpr Color woodDark  = { 120,  60, 20, 255 };
    constexpr Color woodLight = { 185, 120, 50, 255 };
    constexpr Color mossGreen = {  76, 175, 80, 255 };

    for (int i = 0; i < count; ++i) {
        const float angle = RandRange(0.0f, 2.0f * PI);
        const float speed = RandRange(150.0f, 540.0f);
        const Vector2 vel = { std::cos(angle) * speed, std::sin(angle) * speed };
        const Color c = (i % 3 == 0) ? mossGreen : ((i % 2 == 0) ? woodDark : woodLight);
        const float pLife = RandRange(0.45f, 0.95f);

        PushParticle({ pos, vel, c, RandRange(3.0f, 6.5f), pLife, pLife, true });
    }
}

void ParticleSystem::EmitTailSnap(Vector2 pos, Vector2 targetNode) {
    const Vector2 diff = Vector2Subtract(targetNode, pos);
    const float dist = Vector2Length(diff);
    const Vector2 dir = (dist > 0.001f) ? Vector2Scale(diff, 1.0f / dist) : Vector2{ 1.0f, 0.0f };

    const int segments = std::max(1, std::min(15, static_cast<int>(dist / 10.0f)));
    for (int i = 0; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const Vector2 p = Vector2Add(pos, Vector2Scale(diff, t));
        const float jitterX = RandRange(-6.0f, 6.0f);
        const float jitterY = RandRange(-6.0f, 6.0f);

        PushParticle({
            { p.x + jitterX, p.y + jitterY },
            { dir.x * 50.0f + jitterX * 4.0f, dir.y * 50.0f + jitterY * 4.0f },
            Color{ 0, 255, 220, 255 },
            3.5f,
            0.22f,
            0.22f,
            true
        });
    }

    EmitBurst(targetNode, 18, Color{ 0, 255, 230, 255 }, 120.0f, 320.0f, 0.35f);
}

void ParticleSystem::EmitSporeFog(Vector2 pos, float width) {
    if (GetRandomValue(0, 2) != 0) return;
    const float px = pos.x + RandRange(0.0f, std::max(10.0f, width));
    const float py = pos.y + RandRange(-18.0f, 18.0f);
    const float vy = -RandRange(28.0f, 88.0f);
    const float vx = RandRange(-18.0f, 18.0f);

    const Color sporeColor = (GetRandomValue(0, 1) == 0)
        ? Color{ 165, 55, 245, 165 }
        : Color{ 60, 215, 95, 165 };
    const float pLife = RandRange(0.8f, 1.35f);

    PushParticle({ { px, py }, { vx, vy }, sporeColor, RandRange(2.5f, 5.5f), pLife, pLife, true });
}
