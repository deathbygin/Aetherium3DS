#include "fx.h"

#include <math.h>

#include "gfx.h"
#include "theme.h"
#include "ui.h"

#define MAX_PARTICLES 160

typedef struct {
    float x, y, vx, vy;
    float life, max_life;
    float size;
    u32 rgb;
} Particle;

static Particle s_p[MAX_PARTICLES];
static int s_count;
static u32 s_seed = 0x2545F491u;

static float frand(void)
{
    s_seed = s_seed * 1664525u + 1013904223u;
    return (s_seed >> 8) / 16777216.0f;
}

void fx_clear(void)
{
    s_count = 0;
}

void fx_burst(float x, float y, u32 rgb24, int count, float speed)
{
    if (!ui_motion()) {  // reduced motion: a smaller, gentler puff
        count = (count + 2) / 3;
        speed *= 0.5f;
    }
    for (int i = 0; i < count; i++) {
        if (s_count >= MAX_PARTICLES)
            return;
        Particle* p = &s_p[s_count++];
        float a = frand() * 6.2831853f;
        float v = speed * (0.4f + 0.6f * frand());
        p->x = x;
        p->y = y;
        p->vx = cosf(a) * v;
        p->vy = sinf(a) * v;
        p->max_life = p->life = 0.35f + 0.35f * frand();
        p->size = 2.0f + (frand() < 0.3f ? 1.0f : 0.0f);
        // Every third particle is a pale spark for sparkle.
        p->rgb = (i % 3 == 0) ? T_RGB_SPARK : rgb24;
    }
}

void fx_update(float dt)
{
    for (int i = 0; i < s_count;) {
        Particle* p = &s_p[i];
        p->life -= dt;
        if (p->life <= 0) {
            s_p[i] = s_p[--s_count];
            continue;
        }
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->vx *= 0.92f;
        p->vy = p->vy * 0.92f + 60.0f * dt;  // slight gravity
        i++;
    }
}

void fx_draw(void)
{
    for (int i = 0; i < s_count; i++) {
        const Particle* p = &s_p[i];
        float t = p->life / p->max_life;
        u32 c = p->rgb;
        u32 col = C2D_Color32((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF, (u8)(255 * t));
        gfx_rect((int)p->x, (int)p->y, p->size, p->size, col);
    }
}
