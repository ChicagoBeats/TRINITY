#include "SkinRenderer.h"
using namespace juce;

namespace { constexpr float R = 22.f; constexpr int CW = 1200, CH = 600; }

SkinRenderer::SkinRenderer()
{
    Random rng(20260101);
    buildCarbon();

    // glint facets sit on the rim of dragon scales
    const float stepX = R * 1.8f, stepY = R * 0.9f;
    for (int row = 0; row * stepY < CH + R; ++row)
        for (int col = 0; col * stepX < CW + R; ++col)
            if (rng.nextFloat() < 0.32f)
            {
                Facet f;
                f.x = (col * stepX + ((row & 1) ? stepX * 0.5f : 0.f)) / (float) CW;
                f.y = (row * stepY - R * 0.45f) / (float) CH;
                f.phase = rng.nextFloat() * 100.f; f.speed = 0.5f + rng.nextFloat() * 1.8f;
                f.size = 5.f + rng.nextFloat() * 9.f; f.sharp = 18.f + rng.nextFloat() * 50.f;
                f.tint = rng.nextInt(100) < 24 ? rng.nextInt(7) : -1;
                facets.push_back(f);
            }
    for (int i = 0; i < 260; ++i)
    {
        Facet f; f.x = rng.nextFloat(); f.y = rng.nextFloat();
        f.phase = rng.nextFloat() * 100.f; f.speed = 0.4f + rng.nextFloat() * 1.6f;
        f.size = 4.f + rng.nextFloat() * 8.f; f.sharp = 25.f + rng.nextFloat() * 50.f;
        f.tint = rng.nextInt(100) < 24 ? rng.nextInt(7) : -1;
        freeFacets.push_back(f);
    }
    for (int i = 0; i < 9; ++i)
    {
        Orb o; o.x = rng.nextFloat(); o.y = 0.15f + rng.nextFloat() * 0.7f; o.r = 60.f + rng.nextFloat() * 120.f;
        o.sx = 0.1f + rng.nextFloat() * 0.25f; o.sy = 0.08f + rng.nextFloat() * 0.2f; o.ph = rng.nextFloat() * 6.28f;
        o.c = Colour::fromHSV(0.5f + rng.nextFloat() * 0.25f, 0.5f, 1.f, 1.f);
        orbs.push_back(o);
    }
    for (int i = 0; i < 220; ++i)
        dust.push_back({ rng.nextFloat(), rng.nextFloat(), 0.2f + rng.nextFloat(), rng.nextFloat() * 6.28f, 1.5f + rng.nextFloat() * 3.f });
    for (int i = 0; i < 80; ++i)
        cols.push_back({ (float) i / 80.f, 140.f + rng.nextFloat() * 340.f, rng.nextFloat(), 8 + rng.nextInt(14), 2.f + rng.nextFloat() * 6.f, rng.nextInt(10000) });

    for (int i = 0; i < 86; ++i) glyphs[0].add(String::charToString((juce_wchar) (0x30A1 + i)));
    glyphs[1].add("0"); glyphs[1].add("1");
    for (auto c : String("0123456789ABCDEF")) glyphs[2].add(String::charToString(c));
    for (int i = 0; i < 40; ++i) glyphs[3].add(String::charToString((juce_wchar) (0x16A0 + i)));
    for (int i = 0; i < 24; ++i) glyphs[4].add(String::charToString((juce_wchar) (0x03B1 + i)));
}

void SkinRenderer::buildCarbon()
{
    carbon = Image(Image::ARGB, CW, CH, true);
    Graphics g(carbon);
    g.fillAll(Colour(0xff030304));
    const float stepX = R * 1.8f, stepY = R * 0.9f;
    for (int row = 0; row * stepY < CH + R; ++row)
        for (int col = -1; col * stepX < CW + R; ++col)
        {
            const float cx = col * stepX + ((row & 1) ? stepX * 0.5f : 0.f), cy = row * stepY;
            ColourGradient gr(Colour(0xff30343b), cx - R * 0.3f, cy - R * 0.6f, Colour(0xff040405), cx + R * 0.5f, cy + R * 0.95f, true);
            g.setGradientFill(gr); g.fillEllipse(cx - R, cy - R, R * 2, R * 2);
            g.setColour(Colours::black.withAlpha(0.95f)); g.drawEllipse(cx - R, cy - R, R * 2, R * 2, 1.3f);
            Path arc; arc.addCentredArc(cx, cy, R * 0.88f, R * 0.88f, 0.f, -2.5f, -0.65f, true);
            g.setColour(Colour(0xff9aa3b0).withAlpha(0.38f)); g.strokePath(arc, PathStrokeType(1.1f));
            // carbon twill inside each scale
            g.saveState();
            Path clip; clip.addEllipse(cx - R + 1, cy - R + 1, R * 2 - 2, R * 2 - 2);
            g.reduceClipRegion(clip, AffineTransform());
            for (int k = -4; k <= 4; ++k)
            {
                g.setColour((k & 1) ? Colours::white.withAlpha(0.045f) : Colours::black.withAlpha(0.25f));
                g.drawLine(cx - R + k * 5.f, cy + R, cx + R + k * 5.f, cy - R, 1.6f);
            }
            g.restoreState();
        }
}

void SkinRenderer::drawCarbon(Graphics& g, Rectangle<float> a, float opacity)
{
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.setOpacity(opacity);
    g.drawImage(carbon, a);
    g.setOpacity(1.f);
}

void SkinRenderer::drawSweeps(Graphics& g, Rectangle<float> a, double t, float shine)
{
    auto sweep = [&](double speed, float width, float alpha, float off)
    {
        const float pos = (float) std::fmod(t * speed + off, 1.9) - 0.45f;
        const float cx = a.getX() + pos * a.getWidth();
        ColourGradient gr(Colours::transparentWhite, cx - width, a.getY(), Colours::transparentWhite, cx + width, a.getY() + a.getHeight() * 0.35f, false);
        gr.addColour(0.5, Colours::white.withAlpha(alpha * shine));
        g.setGradientFill(gr); g.fillRect(a);
    };
    sweep(0.045, 260.f, 0.075f, 0.0f);
    sweep(0.031, 140.f, 0.05f, 0.9f);
}

void SkinRenderer::drawGlints(Graphics& g, Rectangle<float> a, double t, float shine)
{
    static const Colour spec[7] = { Colour(0xff3d6dff), Colour(0xff35e6ff), Colour(0xff3dff7a), Colour(0xffffee3a), Colour(0xffffc233), Colour(0xffff8a1f), Colour(0xffff2d2d) };
    const float k = a.getWidth() / 2400.f;
    auto draw = [&](const std::vector<Facet>& list)
    {
        for (auto& f : list)
        {
            const float s = std::sin((float) t * f.speed + f.phase);
            if (s <= 0.f) continue;
            const float b = std::pow(s, f.sharp) * shine;
            if (b < 0.035f) continue;
            const float px = a.getX() + f.x * a.getWidth(), py = a.getY() + f.y * a.getHeight(), r = f.size * k * (0.4f + b);
            ColourGradient halo(Colours::white.withAlpha(0.30f * b), px, py, Colours::transparentWhite, px + r * 3.2f, py, true);
            g.setGradientFill(halo); g.fillEllipse(px - r * 3.2f, py - r * 3.2f, r * 6.4f, r * 6.4f);
            g.setColour(Colours::white.withAlpha(jmin(1.f, b * 1.3f)));
            const float L = r * 4.2f, D = L * 0.5f;
            g.drawLine(px - L, py, px + L, py, 1.7f * k * 2.f); g.drawLine(px, py - L, px, py + L, 1.7f * k * 2.f);
            g.drawLine(px - D, py - D, px + D, py + D, 1.1f * k * 2.f); g.drawLine(px - D, py + D, px + D, py - D, 1.1f * k * 2.f);
            g.fillEllipse(px - r * 0.35f, py - r * 0.35f, r * 0.7f, r * 0.7f);
            if (f.tint >= 0 && b > 0.3f)   // dispersion fire
                for (int j = 0; j < 3; ++j)
                {
                    const float ang = (float) t * 0.5f + f.phase + j * 2.1f;
                    const float ox = std::cos(ang) * r * 1.5f, oy = std::sin(ang) * r * 1.5f;
                    g.setColour(spec[(f.tint + j * 2) % 7].withAlpha(0.65f * b));
                    g.fillEllipse(px + ox - r * 0.3f, py + oy - r * 0.3f, r * 0.6f, r * 0.6f);
                }
        }
    };
    draw(facets); draw(freeFacets);
}

void SkinRenderer::drawAura(Graphics& g, Rectangle<float> a, double t)
{
    const float w = a.getWidth(), h = a.getHeight(), tt = (float) t;
    g.setGradientFill(ColourGradient(Colour(0xff04050a), 0, 0, Colour(0xff0e0a1a), w, h, false)); g.fillRect(a);
    drawCarbon(g, a, 0.22f);
    for (int i = 0; i < 7; ++i)   // cloudy void
    {
        const float cx = w * (0.5f + 0.48f * std::sin(tt * 0.03f * (i + 1) + i * 1.7f)), cy = h * (0.5f + 0.4f * std::cos(tt * 0.025f * (i + 2) + i));
        ColourGradient c(Colour::fromHSV(0.58f + 0.04f * i, 0.6f, 0.9f, 0.16f), cx, cy, Colours::transparentBlack, cx + w * 0.3f, cy, true);
        g.setGradientFill(c); g.fillEllipse(cx - w * 0.3f, cy - w * 0.3f, w * 0.6f, w * 0.6f);
    }
    for (int i = 0; i < 5; ++i)   // glass pillars
    {
        const float px = w * (0.08f + 0.21f * i) + std::sin(tt * 0.15f + i) * 40.f, pw = 70.f + 22.f * (i % 3);
        Path p; p.addRectangle(-pw / 2, -h * 0.7f, pw, h * 1.4f);
        auto tr = AffineTransform::rotation(std::sin(tt * 0.1f + i * 1.3f) * 0.2f).translated(px, h * 0.5f);
        ColourGradient gr(Colours::transparentWhite, px - pw, 0, Colours::transparentWhite, px + pw, 0, false);
        gr.addColour(0.35, Colour(0x30bfe8ff)); gr.addColour(0.5, Colour(0x55ffffff)); gr.addColour(0.65, Colour(0x20a0c0ff));
        g.setGradientFill(gr); g.fillPath(p, tr);
        g.setColour(Colour(0x30ffffff)); g.strokePath(p, PathStrokeType(1.5f), tr);
    }
    for (auto& o : orbs)   // rotating translucent glass orbs
    {
        const float cx = w * o.x + std::sin(tt * o.sx + o.ph) * w * 0.05f, cy = h * o.y + std::cos(tt * o.sy + o.ph) * h * 0.05f;
        const float ha = tt * 0.4f + o.ph, hx = cx + std::cos(ha) * o.r * 0.45f, hy = cy + std::sin(ha) * o.r * 0.45f;
        ColourGradient gr(Colours::white.withAlpha(0.32f), hx, hy, o.c.withAlpha(0.06f), cx + o.r, cy + o.r, true);
        g.setGradientFill(gr); g.fillEllipse(cx - o.r, cy - o.r, o.r * 2, o.r * 2);
        g.setColour(Colours::white.withAlpha(0.22f)); g.drawEllipse(cx - o.r, cy - o.r, o.r * 2, o.r * 2, 2.f);
        g.setColour(o.c.withAlpha(0.18f)); g.drawEllipse(cx - o.r * 0.9f, cy - o.r * 0.9f, o.r * 1.8f, o.r * 1.8f, 3.f);
        g.setColour(Colours::white.withAlpha(0.6f)); g.fillEllipse(hx - 5, hy - 5, 10, 10);
    }
    for (int k = 0; k < 4; ++k)   // gentle waves
    {
        Path p; p.startNewSubPath(0, h * (0.66f + 0.05f * k));
        for (float x = 0; x <= w; x += 16.f) p.lineTo(x, h * (0.66f + 0.05f * k) + std::sin(x * 0.004f + tt * 0.4f + k * 1.2f) * 34.f);
        g.setColour(Colour::fromHSV(0.55f + 0.05f * k, 0.5f, 1.f, 0.13f)); g.strokePath(p, PathStrokeType(2.f));
    }
    for (auto& d : dust)   // glowing dust
    {
        const float x = w * std::fmod(d.x + tt * d.sp * 0.01f, 1.f), y = h * (d.y + std::sin(tt * 0.3f + d.ph) * 0.012f);
        const float tw = 0.25f + 0.75f * std::pow(std::sin(tt * d.sp + d.ph), 2.f);
        g.setColour(Colour(0xffbfe8ff).withAlpha(0.12f * tw)); g.fillEllipse(x - d.sz * 2, y - d.sz * 2, d.sz * 4, d.sz * 4);
        g.setColour(Colours::white.withAlpha(0.7f * tw)); g.fillEllipse(x - d.sz * 0.5f, y - d.sz * 0.5f, d.sz, d.sz);
    }
}

void SkinRenderer::drawMatrix(Graphics& g, Rectangle<float> a, double t, int skin)
{
    struct Pal { uint32 head, body; bool up; };
    static const Pal pals[5] = { { 0xffd8ffd8, 0xff00ff55, false }, { 0xffffd0d0, 0xffff1e2d, false }, { 0xffd0ffff, 0xff00e5ff, false },
                                 { 0xfffff4c8, 0xffffb300, false }, { 0xffeed8ff, 0xffb050ff, true } };
    const int pi = jlimit(0, 4, skin - 2); const auto& pal = pals[pi]; const auto& set = glyphs[pi];
    g.fillAll(Colour(0xff020403));
    drawCarbon(g, a, 0.5f);
    g.setColour(Colours::black.withAlpha(0.5f)); g.fillRect(a);
    const float k = a.getWidth() / 2400.f, gs = 28.f * k;
    g.setFont(Font("Consolas", 24.f * k, Font::plain));
    for (auto& c : cols)
    {
        const float x = a.getX() + c.x * a.getWidth() + 4.f * k, period = a.getHeight() + c.len * gs + gs;
        const float head = (float) std::fmod(t * c.speed * k + c.off * period, period);
        for (int j = 0; j < c.len; ++j)
        {
            float y = head - j * gs; if (y < -gs || y > a.getHeight() + gs) continue;
            y = pal.up ? a.getBottom() - y : a.getY() + y;
            const int gi = std::abs(c.idx * 131 + j * 17 + (int) (t * c.flick)) % set.size();
            if (j == 0)
            {
                g.setColour(Colour(pal.body).withAlpha(0.22f)); g.fillEllipse(x - gs * 0.4f, y - gs * 1.1f, gs * 1.6f, gs * 1.6f);
                g.setColour(Colour(pal.head));
            }
            else g.setColour(Colour(pal.body).withAlpha(std::pow(1.f - (float) j / (float) c.len, 1.7f) * 0.9f));
            g.drawSingleLineText(set[gi], (int) x, (int) y);
        }
    }
}

void SkinRenderer::paint(Graphics& g, Rectangle<float> area, double t, int skin, float shine)
{
    if (skin == 0) { drawCarbon(g, area, 1.f); drawSweeps(g, area, t, shine); drawGlints(g, area, t, shine); }
    else if (skin == 1) { drawAura(g, area, t); drawGlints(g, area, t, shine * 0.8f); }
    else { drawMatrix(g, area, t, skin); drawGlints(g, area, t, shine * 0.6f); }
}
