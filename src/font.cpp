#include "pch.h"
#include "font.h"
#include <array>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include "../external/stb/stb_truetype.h"

#pragma warning(disable : 4244)
#pragma warning(disable : 4996)

Font::Font() {
    strncpy(name_, "Verdana", 63);
    size_ = 12;
    weight_ = 700;
    texture_id_ = 0;
}

Font::Font(char *name, int size, int weight) {
    strncpy(name_, name, 63);
    size_ = size;
    weight_ = weight;
    texture_id_ = 0;
}

void Font::SetFont(char *font_name) { strncpy(name_, font_name, 63); }
void Font::SetSize(int size) { size_ = size; }
void Font::SetWeight(int weight) { weight_ = weight; }

namespace {

    const int kAtlasSize = 512;
    const int kFirstChar = 32;
    const int kCharCount = 96;

    MAT2 IdentityTransform() {
        MAT2 transform = {};
        transform.eM11.value = 1;
        transform.eM22.value = 1;
        return transform;
    }

    void CopyGray8Glyph(const unsigned char *src, int glyph_w, int glyph_h, unsigned char *atlas, int atlas_x,
                        int atlas_y) {
        const int stride = (glyph_w + 3) & ~3;
        for (int row = 0; row < glyph_h; row++) {
            for (int col = 0; col < glyph_w; col++) {
                const unsigned char coverage = src[(row * stride) + col];
                atlas[((atlas_y + row) * kAtlasSize) + atlas_x + col] =
                        static_cast<unsigned char>((coverage * 255) / 64);
            }
        }
    }

    void CopyMonoGlyph(const unsigned char *src, int glyph_w, int glyph_h, unsigned char *atlas, int atlas_x,
                       int atlas_y) {
        const int stride = ((glyph_w + 31) / 32) * 4;
        for (int row = 0; row < glyph_h; row++) {
            for (int col = 0; col < glyph_w; col++) {
                const unsigned char bits = src[(row * stride) + (col / 8)];
                const bool on = (bits & (0x80 >> (col % 8))) != 0;
                atlas[((atlas_y + row) * kAtlasSize) + atlas_x + col] = on ? 255 : 0;
            }
        }
    }

    bool LoadGlyphBitmap(HDC hdc, UINT ch, const MAT2 &transform, UINT *format, GLYPHMETRICS *metrics,
                         DWORD *glyph_size) {
        *format = GGO_GRAY8_BITMAP;
        *glyph_size = GetGlyphOutlineA(hdc, ch, *format, metrics, 0, nullptr, &transform);
        if (*glyph_size != GDI_ERROR) {
            return true;
        }

        *format = GGO_BITMAP;
        *glyph_size = GetGlyphOutlineA(hdc, ch, *format, metrics, 0, nullptr, &transform);
        if (*glyph_size != GDI_ERROR) {
            return true;
        }

        INT char_width = 0;
        if (GetCharWidth32A(hdc, ch, ch, &char_width) != 0) {
            metrics->gmCellIncX = static_cast<SHORT>(char_width);
        }
        return false;
    }

    void BakeGlyphAtlas(HDC hdc, unsigned char *atlas, stbtt_bakedchar *baked_chars) {
        const MAT2 transform = IdentityTransform();
        int atlas_x = 1;
        int atlas_y = 1;
        int row_height = 0;

        for (int i = 0; i < kCharCount; i++) {
            const UINT ch = static_cast<UINT>(i + kFirstChar);
            GLYPHMETRICS metrics = {};
            UINT format = GGO_GRAY8_BITMAP;
            DWORD glyph_size = 0;
            const bool has_outline = LoadGlyphBitmap(hdc, ch, transform, &format, &metrics, &glyph_size);

            int glyph_w = static_cast<int>(metrics.gmBlackBoxX);
            int glyph_h = static_cast<int>(metrics.gmBlackBoxY);
            const int packed_w = glyph_w;
            const int packed_h = glyph_h;
            if (has_outline && (glyph_w > 0) && (glyph_h > 0) && (glyph_size > 0)) {
                if (atlas_x + glyph_w + 1 >= kAtlasSize) {
                    atlas_x = 1;
                    atlas_y += row_height + 1;
                    row_height = 0;
                }
                if (atlas_y + glyph_h + 1 >= kAtlasSize) {
                    break;
                }

                std::vector<unsigned char> glyph_buf(glyph_size);
                if (GetGlyphOutlineA(hdc, ch, format, &metrics, glyph_size, glyph_buf.data(), &transform) !=
                    GDI_ERROR) {
                    glyph_w = std::min(packed_w, static_cast<int>(metrics.gmBlackBoxX));
                    glyph_h = std::min(packed_h, static_cast<int>(metrics.gmBlackBoxY));
                    if (format == GGO_GRAY8_BITMAP) {
                        CopyGray8Glyph(glyph_buf.data(), glyph_w, glyph_h, atlas, atlas_x, atlas_y);
                    } else {
                        CopyMonoGlyph(glyph_buf.data(), glyph_w, glyph_h, atlas, atlas_x, atlas_y);
                    }

                    baked_chars[i].x0 = static_cast<unsigned short>(atlas_x);
                    baked_chars[i].y0 = static_cast<unsigned short>(atlas_y);
                    baked_chars[i].x1 = static_cast<unsigned short>(atlas_x + glyph_w);
                    baked_chars[i].y1 = static_cast<unsigned short>(atlas_y + glyph_h);

                    atlas_x += glyph_w + 1;
                    row_height = std::max(row_height, glyph_h);
                }
            }

            baked_chars[i].xoff = static_cast<float>(metrics.gmptGlyphOrigin.x);
            baked_chars[i].yoff = static_cast<float>(-metrics.gmptGlyphOrigin.y);
            baked_chars[i].xadvance = static_cast<float>(metrics.gmCellIncX);
        }
    }

} // namespace

void Font::InitText() {
    HDC hdc = CreateCompatibleDC(nullptr);
    if (hdc == nullptr) {
        return;
    }

    HFONT font_handle = CreateFontA(size_, 0, 0, 0, weight_, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_TT_ONLY_PRECIS,
                                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name_);

    if (font_handle == nullptr) {
        DeleteDC(hdc);
        return;
    }

    HGDIOBJ old_font = SelectObject(hdc, font_handle);

    unsigned char t_bitmap[kAtlasSize * kAtlasSize]; // NOLINT(modernize-avoid-c-arrays)
    ZeroMemory(t_bitmap, sizeof(t_bitmap));
    ZeroMemory(cdata_, sizeof(cdata_));
    BakeGlyphAtlas(hdc, t_bitmap, cdata_);

    SelectObject(hdc, old_font);
    DeleteObject(font_handle);
    DeleteDC(hdc);

    if (texture_id_ != 0) {
        glDeleteTextures(1, &texture_id_);
    }
    glGenTextures(1, &texture_id_);
    glBindTexture(GL_TEXTURE_2D, texture_id_);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, kAtlasSize, kAtlasSize, 0, GL_ALPHA, GL_UNSIGNED_BYTE, t_bitmap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    cheight_ = (float) size_;
    for (int i = 0; i < 256; i++) {
        cwidth_[i] = (i >= kFirstChar && i < kFirstChar + kCharCount) ? cdata_[i - kFirstChar].xadvance : 0.0F;
    }
}

void Font::Print(int x, int y, int r, int g, int b, int a, BYTE flags, int maxlen, char *string, ...) {
    if ((string == nullptr) || (texture_id_ == 0U)) {
        return;
    }

    std::array<char, 256> text{};
    va_list args;
    va_start(args, string);
    vsprintf(text.data(), string, args);
    va_end(args);

    float drawlen = 0;
    for (char *p = text.data(); *p != 0; p++) {
        drawlen += cwidth_[(unsigned char) *p];
        if (maxlen > 0 && drawlen >= static_cast<float>(maxlen)) {
            *p = 0;
            break;
        }
    }

    auto fx = (float) x;
    auto fy = (float) y;

    if ((flags & FL_CENTER_X) != 0) {
        fx -= (drawlen / 2.0F);
    }
    if ((flags & FL_RIGHT) != 0) {
        fx -= drawlen;
    }
    if ((flags & FL_CENTER_Y) != 0) {
        fy += (cheight_ / 2.0F);
    }

    // 1. Save all attributes (Blending, Alpha Test, Textures, etc.)
    glPushAttrib(GL_ALL_ATTRIB_BITS);

    // 2. Save the current texture bound by the engine
    GLint last_texture;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &last_texture);

    // 3. Setup our specific environment
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture_id_);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glDisable(GL_ALPHA_TEST); // Usually needed for font textures

    // Shadow / Outline
    if ((flags & FL_OUTLINE) != 0) {
        Render(fx - 1, fy, 0, 0, 0, a, text.data());
        Render(fx + 1, fy, 0, 0, 0, a, text.data());
        Render(fx, fy - 1, 0, 0, 0, a, text.data());
        Render(fx, fy + 1, 0, 0, 0, a, text.data());
    }

    if ((flags & FL_BACKDROP) != 0) {
        Render(fx + 1, fy + 1, 0, 0, 0, a, text.data());
    }

    // Main text
    Render(fx, fy, r, g, b, a, text.data());

    // 4. RESTORE: Put the engine's texture back
    glBindTexture(GL_TEXTURE_2D, last_texture);

    // 5. RESTORE: Put all flags/colors back
    glPopAttrib();
}

void Font::Render(float x, float y, int r, int g, int b, int a, const char *string) {
    glColor4ub(r, g, b, a);
    glBegin(GL_QUADS);
    for (int i = 0; string[i] != 0; i++) {
        auto c = (unsigned char) string[i];
        if (c >= 32 && c < 128) {
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(cdata_, 512, 512, c - 32, &x, &y, &q, 1);
            glTexCoord2f(q.s0, q.t0);
            glVertex2f(q.x0, q.y0);
            glTexCoord2f(q.s1, q.t0);
            glVertex2f(q.x1, q.y0);
            glTexCoord2f(q.s1, q.t1);
            glVertex2f(q.x1, q.y1);
            glTexCoord2f(q.s0, q.t1);
            glVertex2f(q.x0, q.y1);
        }
    }
    glEnd();
}

Font font_general("Verdana", 24);
Font font_health_bar("Verdana", 16);
Font font_round_timer("Verdana", 24);
Font font_team_score("Verdana", 16);
Font font_team_names("Verdana", 32);
