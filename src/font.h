#ifndef CFONT_H
#define CFONT_H

#include <windows.h>

// Alignment and Style Flags
#define FL_NONE 0
#define FL_OUTLINE (1 << 0)
#define FL_BACKDROP (1 << 1)
#define FL_CENTER_X (1 << 2)
#define FL_CENTER_Y (1 << 3)
#define FL_RIGHT (1 << 4)

class Font {
public:
    Font();
    Font(char *name, int size, int weight = 700);

    void InitText();
    void SetFont(char *font_name);
    void SetSize(int size);
    void SetWeight(int weight);

    // Draws string as it is. Format numbers before the call: names can contain '%'.
    void Print(int x, int y, int r, int g, int b, int a, BYTE flags, int maxlen, const char *string);

private:
    struct Glyph {
        unsigned short x0, y0, x1, y1;
        float xoff, yoff, xadvance;
    };

    static void BakeGlyphAtlas(HDC hdc, unsigned char *atlas, Glyph *glyphs);
    void Render(float x, float y, int r, int g, int b, int a, const char *string);

    char name_[64]; // NOLINT(modernize-avoid-c-arrays)
    int size_;
    int weight_;
    unsigned int texture_id_;
    Glyph cdata_[96]; // ASCII 32..127 // NOLINT(modernize-avoid-c-arrays)
    float cheight_;
    float cwidth_[256]; // NOLINT(modernize-avoid-c-arrays)
};

// Global HUD Font Instances
extern Font font_general;
extern Font font_health_bar;
extern Font font_round_timer;
extern Font font_team_score;
extern Font font_team_names;

#endif // CFONT_H
