#include "pch.h"
#include "font.h"
#include <array>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include "../external/stb/stb_truetype.h"

#pragma warning(disable : 4244)
#pragma warning(disable : 4996)

CFont::CFont() {
    strncpy(name, "Verdana", 63);
    size = 12;
    weight = 700;
    textureID = 0;
}

CFont::CFont(char *i_name, int i_size, int i_weight) {
    strncpy(name, i_name, 63);
    size = i_size;
    weight = i_weight;
    textureID = 0;
}

void CFont::SetFont(char *szFont) { strncpy(name, szFont, 63); }
void CFont::SetSize(int iSize) { this->size = iSize; }
void CFont::SetWeight(int i_weight) { this->weight = i_weight; }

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

    void CopyGray8Glyph(const unsigned char *src, int glyphW, int glyphH, unsigned char *atlas, int atlasX,
                        int atlasY) {
        const int stride = (glyphW + 3) & ~3;
        for (int row = 0; row < glyphH; row++) {
            for (int col = 0; col < glyphW; col++) {
                const unsigned char coverage = src[(row * stride) + col];
                atlas[((atlasY + row) * kAtlasSize) + atlasX + col] = static_cast<unsigned char>((coverage * 255) / 64);
            }
        }
    }

    void CopyMonoGlyph(const unsigned char *src, int glyphW, int glyphH, unsigned char *atlas, int atlasX, int atlasY) {
        const int stride = ((glyphW + 31) / 32) * 4;
        for (int row = 0; row < glyphH; row++) {
            for (int col = 0; col < glyphW; col++) {
                const unsigned char bits = src[(row * stride) + (col / 8)];
                const bool on = (bits & (0x80 >> (col % 8))) != 0;
                atlas[((atlasY + row) * kAtlasSize) + atlasX + col] = on ? 255 : 0;
            }
        }
    }

    bool LoadGlyphBitmap(HDC hDC, UINT ch, const MAT2 &transform, UINT *format, GLYPHMETRICS *metrics,
                         DWORD *glyphSize) {
        *format = GGO_GRAY8_BITMAP;
        *glyphSize = GetGlyphOutlineA(hDC, ch, *format, metrics, 0, nullptr, &transform);
        if (*glyphSize != GDI_ERROR) {
            return true;
        }

        *format = GGO_BITMAP;
        *glyphSize = GetGlyphOutlineA(hDC, ch, *format, metrics, 0, nullptr, &transform);
        if (*glyphSize != GDI_ERROR) {
            return true;
        }

        INT charWidth = 0;
        if (GetCharWidth32A(hDC, ch, ch, &charWidth) != 0) {
            metrics->gmCellIncX = static_cast<SHORT>(charWidth);
        }
        return false;
    }

    void BakeGlyphAtlas(HDC hDC, unsigned char *atlas, stbtt_bakedchar *bakedChars) {
        const MAT2 transform = IdentityTransform();
        int atlasX = 1;
        int atlasY = 1;
        int rowHeight = 0;

        for (int i = 0; i < kCharCount; i++) {
            const UINT ch = static_cast<UINT>(i + kFirstChar);
            GLYPHMETRICS metrics = {};
            UINT format = GGO_GRAY8_BITMAP;
            DWORD glyphSize = 0;
            const bool hasOutline = LoadGlyphBitmap(hDC, ch, transform, &format, &metrics, &glyphSize);

            int glyphW = static_cast<int>(metrics.gmBlackBoxX);
            int glyphH = static_cast<int>(metrics.gmBlackBoxY);
            const int packedW = glyphW;
            const int packedH = glyphH;
            if (hasOutline && (glyphW > 0) && (glyphH > 0) && (glyphSize > 0)) {
                if (atlasX + glyphW + 1 >= kAtlasSize) {
                    atlasX = 1;
                    atlasY += rowHeight + 1;
                    rowHeight = 0;
                }
                if (atlasY + glyphH + 1 >= kAtlasSize) {
                    break;
                }

                std::vector<unsigned char> glyphBuf(glyphSize);
                if (GetGlyphOutlineA(hDC, ch, format, &metrics, glyphSize, glyphBuf.data(), &transform) != GDI_ERROR) {
                    glyphW = std::min(packedW, static_cast<int>(metrics.gmBlackBoxX));
                    glyphH = std::min(packedH, static_cast<int>(metrics.gmBlackBoxY));
                    if (format == GGO_GRAY8_BITMAP) {
                        CopyGray8Glyph(glyphBuf.data(), glyphW, glyphH, atlas, atlasX, atlasY);
                    } else {
                        CopyMonoGlyph(glyphBuf.data(), glyphW, glyphH, atlas, atlasX, atlasY);
                    }

                    bakedChars[i].x0 = static_cast<unsigned short>(atlasX);
                    bakedChars[i].y0 = static_cast<unsigned short>(atlasY);
                    bakedChars[i].x1 = static_cast<unsigned short>(atlasX + glyphW);
                    bakedChars[i].y1 = static_cast<unsigned short>(atlasY + glyphH);

                    atlasX += glyphW + 1;
                    rowHeight = std::max(rowHeight, glyphH);
                }
            }

            bakedChars[i].xoff = static_cast<float>(metrics.gmptGlyphOrigin.x);
            bakedChars[i].yoff = static_cast<float>(-metrics.gmptGlyphOrigin.y);
            bakedChars[i].xadvance = static_cast<float>(metrics.gmCellIncX);
        }
    }

} // namespace

void CFont::InitText() {
    HDC hDC = CreateCompatibleDC(nullptr);
    if (hDC == nullptr) {
        return;
    }

    HFONT hFont = CreateFontA(size, 0, 0, 0, weight, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_TT_ONLY_PRECIS,
                              CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);

    if (hFont == nullptr) {
        DeleteDC(hDC);
        return;
    }

    HGDIOBJ oldFont = SelectObject(hDC, hFont);

    unsigned char t_bitmap[kAtlasSize * kAtlasSize];
    ZeroMemory(t_bitmap, sizeof(t_bitmap));
    ZeroMemory(cdata, sizeof(cdata));
    BakeGlyphAtlas(hDC, t_bitmap, cdata);

    SelectObject(hDC, oldFont);
    DeleteObject(hFont);
    DeleteDC(hDC);

    if (textureID != 0) {
        glDeleteTextures(1, &textureID);
    }
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, kAtlasSize, kAtlasSize, 0, GL_ALPHA, GL_UNSIGNED_BYTE, t_bitmap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    cheight = (float) size;
    for (int i = 0; i < 256; i++) {
        cwidth[i] = (i >= kFirstChar && i < kFirstChar + kCharCount) ? cdata[i - kFirstChar].xadvance : 0.0F;
    }
}

void CFont::Print(int x, int y, int r, int g, int b, int a, BYTE flags, int maxlen, char *string, ...) {
    if ((string == nullptr) || (textureID == 0U)) {
        return;
    }

    std::array<char, 256> strText{};
    va_list args;
    va_start(args, string);
    vsprintf(strText.data(), string, args);
    va_end(args);

    float drawlen = 0;
    for (char *p = strText.data(); *p != 0; p++) {
        drawlen += cwidth[(unsigned char) *p];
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
        fy += (cheight / 2.0F);
    }

    // 1. Save all attributes (Blending, Alpha Test, Textures, etc.)
    glPushAttrib(GL_ALL_ATTRIB_BITS);

    // 2. Save the current texture bound by the engine
    GLint last_texture;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &last_texture);

    // 3. Setup our specific environment
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glDisable(GL_ALPHA_TEST); // Usually needed for font textures

    // Shadow / Outline
    if ((flags & FL_OUTLINE) != 0) {
        Render(fx - 1, fy, 0, 0, 0, a, strText.data());
        Render(fx + 1, fy, 0, 0, 0, a, strText.data());
        Render(fx, fy - 1, 0, 0, 0, a, strText.data());
        Render(fx, fy + 1, 0, 0, 0, a, strText.data());
    }

    if ((flags & FL_BACKDROP) != 0) {
        Render(fx + 1, fy + 1, 0, 0, 0, a, strText.data());
    }

    // Main text
    Render(fx, fy, r, g, b, a, strText.data());

    // 4. RESTORE: Put the engine's texture back
    glBindTexture(GL_TEXTURE_2D, last_texture);

    // 5. RESTORE: Put all flags/colors back
    glPopAttrib();
}

void CFont::Render(float x, float y, int r, int g, int b, int a, const char *string) {
    glColor4ub(r, g, b, a);
    glBegin(GL_QUADS);
    for (int i = 0; string[i] != 0; i++) {
        auto c = (unsigned char) string[i];
        if (c >= 32 && c < 128) {
            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(cdata, 512, 512, c - 32, &x, &y, &q, 1);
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

CFont g_fontGeneral("Verdana", 24);
CFont g_fontHealthBar("Verdana", 16);
CFont g_fontRoundTimer("Verdana", 24);
CFont g_fontTeamScore("Verdana", 16);
CFont g_fontTeamNames("Verdana", 32);
