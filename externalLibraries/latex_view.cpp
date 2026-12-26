// The cLaTeXMath library decides where every symbol of a formula goes, but it cannot draw
// in a raylib window. This file does the drawing:
//   1. paint the formula's letters and lines onto an image
//   2. turn the image into a texture and keep it, so each formula is painted only once
//   3. show the texture

#include <algorithm>
#include <cmath>
#include <map>

#include "latex.h" // cLaTeXMath

// cLaTeXMath and raylib both define these colour names; keep raylib's
#undef BLACK
#undef WHITE
#undef RED
#undef GREEN
#undef BLUE
#undef YELLOW
#undef MAGENTA
#include "latex_view.h"

// stb_truetype reads the .ttf font files and turns a letter into pixels
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include <stb_truetype.h>

using namespace std;
using namespace tex;

const int SHARPNESS = 2; // paint at double size, then shrink, for smooth edges
const int MARGIN = 4;    // empty pixels around each formula

// ------------------------------------------------ fonts (cLaTeXMath asks for these)

// each font file is loaded once and then reused
const stbtt_fontinfo *loadFont(const string &path)
{
    static map<string, stbtt_fontinfo> fonts;

    if (fonts.count(path) == 0)
    {
        int bytes = 0;
        unsigned char *data = LoadFileData(path.c_str(), &bytes); // stays in memory while the game runs
        if (!data || !stbtt_InitFont(&fonts[path], data, 0))
            TraceLog(LOG_FATAL, "Cannot load LaTeX font: %s", path.c_str());
    }
    return &fonts[path];
}

// A font file at one size. (raylib also has a "Font", so the library's is written tex::Font.)
struct LatexFont : tex::Font
{
    const stbtt_fontinfo *file;
    float size;

    LatexFont(const stbtt_fontinfo *file, float size) : file(file), size(size) {}

    float getSize() const override { return size; }
    sptr<tex::Font> deriveFont(int) const override { return sptrOf<LatexFont>(file, size); }
    bool operator==(const tex::Font &other) const override { return this == &other; }
    bool operator!=(const tex::Font &other) const override { return this != &other; }
};

// The library also wants a way to draw non-English text. The game has none, so it does nothing.
struct NoText : TextLayout
{
    void getBounds(Rect &bounds) override { bounds = Rect(); }
    void draw(Graphics2D &, float, float) override {}
};

tex::Font *tex::Font::create(const string &path, float size) { return new LatexFont(loadFont(path), size); }
sptr<tex::Font> tex::Font::_create(const string &, int, float size) { return sptrOf<LatexFont>(nullptr, size); }
sptr<TextLayout> TextLayout::create(const wstring &, const sptr<tex::Font> &) { return sptrOf<NoText>(); }

// ------------------------------------------------ painting onto an image

// cLaTeXMath calls these functions to draw a formula. The game's formulas only need
// letters (drawChar), flat lines (fraction bars) and filled rectangles, plus moving and resizing.
struct Painter : Graphics2D
{
    Image &image;
    color ink = black;
    Stroke stroke;
    const LatexFont *font = nullptr;
    float x0 = 0, y0 = 0;         // where (0, 0) currently is
    float zoomX = 1, zoomY = 1;   // current scale

    Painter(Image &image) : image(image) {}

    // colours one pixel; strength 0..1 makes the edges smooth
    void paintPixel(int x, int y, float strength)
    {
        if (x < 0 || y < 0 || x >= image.width || y >= image.height)
            return;

        unsigned char *pixel = (unsigned char *)image.data + 4 * (y * image.width + x); // red, green, blue, alpha
        float alpha = strength * color_a(ink) / 255.0f;
        pixel[0] = color_r(ink);
        pixel[1] = color_g(ink);
        pixel[2] = color_b(ink);
        pixel[3] = (unsigned char)lround(255 * alpha + pixel[3] * (1 - alpha));
    }

    void drawChar(wchar_t letter, float x, float y) override
    {
        float left = x0 + x * zoomX;
        float baseline = y0 + y * zoomY;
        float scale = stbtt_ScaleForMappingEmToPixels(font->file, font->size * zoomY);

        int width = 0, height = 0, offsetX = 0, offsetY = 0;
        unsigned char *glyph = stbtt_GetCodepointBitmapSubpixel(
            font->file, scale * zoomX / zoomY, scale, left - floor(left), baseline - floor(baseline),
            letter, &width, &height, &offsetX, &offsetY);

        for (int row = 0; row < height; row++)
            for (int col = 0; col < width; col++)
                paintPixel((int)floor(left) + offsetX + col, (int)floor(baseline) + offsetY + row,
                           glyph[row * width + col] / 255.0f);
        stbtt_FreeBitmap(glyph, nullptr);
    }

    void fillRect(float x, float y, float w, float h) override
    {
        float left = x0 + x * zoomX, top = y0 + y * zoomY;
        float right = left + w * zoomX, bottom = top + h * zoomY;

        // a pixel that is only partly inside the rectangle is painted more faintly
        for (int py = (int)floor(top); py < bottom; py++)
            for (int px = (int)floor(left); px < right; px++)
                paintPixel(px, py, (min(right, px + 1.0f) - max(left, (float)px)) *
                                       (min(bottom, py + 1.0f) - max(top, (float)py)));
    }

    // a fraction bar is a flat line, which is the same as a thin rectangle
    void drawLine(float x1, float y, float x2, float) override
    {
        fillRect(x1, y - stroke.lineWidth / 2, x2 - x1, stroke.lineWidth);
    }

    void translate(float dx, float dy) override { x0 += dx * zoomX; y0 += dy * zoomY; }
    void scale(float sx, float sy) override { zoomX *= sx; zoomY *= sy; }
    float sx() const override { return zoomX; }
    float sy() const override { return zoomY; }
    void reset() override { x0 = y0 = 0; zoomX = zoomY = 1; }

    // simple remembering of settings
    void setColor(color c) override { ink = c; }
    color getColor() const override { return ink; }
    void setStroke(const Stroke &s) override { stroke = s; }
    const Stroke &getStroke() const override { return stroke; }
    void setStrokeWidth(float width) override { stroke.lineWidth = width; }
    void setFont(const tex::Font *f) override { font = static_cast<const LatexFont *>(f); }
    const tex::Font *getFont() const override { return font; }

    // required by the library, but never used by the game's formulas
    void rotate(float) override {}
    void rotate(float, float, float) override {}
    void drawText(const wstring &, float, float) override {}
    void drawRect(float, float, float, float) override {}
    void drawRoundRect(float, float, float, float, float, float) override {}
    void fillRoundRect(float, float, float, float, float, float) override {}
};

// ------------------------------------------------ what the game calls

static map<string, Texture2D> pictures; // formulas already painted

Texture2D paintFormula(const string &code, int fontSize, Color c)
{
    wstring wideCode(code.begin(), code.end()); // the game's LaTeX is plain English text
    TeXRender *formula = LaTeX::parse(wideCode, 4000, fontSize * SHARPNESS, fontSize, argb(c.a, c.r, c.g, c.b));

    Image image = GenImageColor(formula->getWidth() + 2 * MARGIN, formula->getHeight() + 2 * MARGIN, BLANK);
    Painter painter(image);
    formula->draw(painter, MARGIN, MARGIN);
    delete formula;

    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP); // stops one edge showing on the opposite one
    return texture;
}

static void forgetPictures()
{
    for (auto &picture : pictures)
        UnloadTexture(picture.second);
    pictures.clear();
}

void startLatex()
{
    LaTeX::init(LATEX_RES_DIR); // the library's font folder, set in CMakeLists.txt
}

void stopLatex()
{
    forgetPictures();
    LaTeX::release();
}

void tidyLatexCache()
{
    if (pictures.size() > 500)
        forgetPictures();
}

void drawLatex(const string &code, Rectangle box, int fontSize, Color color)
{
    if (code.empty())
        return;

    string key = to_string(fontSize) + " " + to_string(ColorToInt(color)) + " " + code;
    if (pictures.count(key) == 0)
        pictures[key] = paintFormula(code, fontSize, color);
    Texture2D picture = pictures[key];

    // centre it in the box, shrinking it if it does not fit
    float width = (float)picture.width / SHARPNESS;
    float height = (float)picture.height / SHARPNESS;
    float shrink = min({1.0f, box.width / width, box.height / height});
    width *= shrink;
    height *= shrink;

    DrawTexturePro(picture, {0, 0, (float)picture.width, (float)picture.height},
                   {round(box.x + (box.width - width) / 2), round(box.y + (box.height - height) / 2), width, height},
                   {0, 0}, 0, WHITE);
}
