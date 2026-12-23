// ************************************************************************************
// Filename: font.cpp
//
// KEKW: I rewrote it almost competely 31.07.2026 during listening to
//       "Farewell Automation - Combination-K" (on youtube)
//
// ************************************************************************************
#include <CoreCommon/pch.h>
#include "font.h"
#pragma warning (disable : 4996)


namespace Core
{

Font::Font(const TexID fontTexId, const char* fontDataFilepath) :
    fontTexId_(fontTexId),
    chars_(nullptr),
    fontScale_(1.0f),
    fontHeight_(32),
    cellWidth_(0),
    cellHeight_(0),
    startChar_(32),
    charsInRow_(0),
    charsInCol_(0)
{
    memset(offsets_, 0, sizeof(offsets_));
    memset(widths_, 0, sizeof(widths_));

    ReadFontData(fontDataFilepath);
}

Font::~Font()
{
    SafeDelete(chars_);
}

//---------------------------------------------------------
// the height is for proper building of the font vertices data
//---------------------------------------------------------
void Font::SetHeight(const uint16 h)
{
    assert(h != 0);
    fontHeight_ = h;
}

//---------------------------------------------------------
// setup a scale for this font
//---------------------------------------------------------
void Font::SetScale(const float s)
{
    assert(s > 0.0f);
    fontScale_ = s;
}

//---------------------------------------------------------
// Desc:  build vertices array by input string
// Args:  vertices - output vertices array
//        str      - text content
//        strLen   - length of the text
//        drawAtX  - left position of the text on the screen
//        drawAtY  - top position of the text on the screen
//---------------------------------------------------------
void Font::BuildVertices(
    Core::VertexFont* vertices,
    const char* str,
    const size_t strLen,
    const float drawAtX,
    const float drawAtY) const
{
    assert(vertices);
    assert(str && str[0] != '\0');
    assert(strLen > 0);


    float       drawX      = drawAtX;
    const float topY       = drawAtY;
    const float fontScale  = fontScale_;
    const float bottomY    = topY - (fontHeight_ * fontScale);
    const float spaceWidth = (float)(widths_[32]) * fontScale;

    // go through each character of the input sentence
    for (int i = 0, symbolIdx = 0; symbolIdx < strLen; ++symbolIdx)
    {
        const int symbol = str[symbolIdx] - 32;

        // the symbol texture params
        const float tu0   = offsets_[symbol].tu0;
        const float tu1   = offsets_[symbol].tu1;
        const float tv0   = offsets_[symbol].tv0;
        const float tv1   = offsets_[symbol].tv1;
        const float width = (float)(widths_[symbol]) * fontScale;

        // set pos(x,y) and texture(tu,tv) for each font vertex:
        // top left, bottom right, bottom left, top right
        vertices[i++] = { { drawX, topY },            { tu0, tv0 } };
        vertices[i++] = { { drawX + width, bottomY }, { tu1, tv1 } };
        vertices[i++] = { { drawX, bottomY },         { tu0, tv1 } };
        vertices[i++] = { { drawX + width, topY },    { tu1, tv0 } };
            
        // shift the drawing position by char width (in pixels)
        drawX += (width);

    }
}

//---------------------------------------------------------
// STATIC METHOD:
// builds an indices array for indexing font's vertices
//---------------------------------------------------------
void Font::BuildIndices(UINT* indices, const size numIndices)
{
    CAssert::True((indices != nullptr) && (numIndices > 0), "invalid input params");
    
    for (UINT vIdx = 0, arrIdx = 0; arrIdx < (UINT)numIndices;)
    {
        // insert 6 indices at this position

        // first triangle 
        indices[arrIdx++] = vIdx + 0;
        indices[arrIdx++] = vIdx + 1;
        indices[arrIdx++] = vIdx + 2;

        // second triangle
        indices[arrIdx++] = vIdx + 0;
        indices[arrIdx++] = vIdx + 3;
        indices[arrIdx++] = vIdx + 1;

        // stride by 4 (the number of vertices in a symbol)
        vIdx += 4;  
    }
}

//---------------------------------------------------------
// memory allocation
// any Font object is aligned on 16 in the memory
//---------------------------------------------------------
void* Font::operator new(size_t i)
{
    if (void* ptr = _aligned_malloc(i, 16))
    {
        return ptr;
    }

    LogErr(LOG, "can't alloc mem for object");
    throw std::bad_alloc{};
}

void Font::operator delete(void* p)
{
    _aligned_free(p);
}

//---------------------------------------------------------
// read in font's params from a file
//---------------------------------------------------------
void Font::ReadFontData(const char* filepath)
{
    assert(filepath && filepath[0] != '\0');

    FILE* fp = fopen(filepath, "r");
    if (!fp)
    {
        LogErr(LOG, ERR_OPEN_FILE, filepath);
        return;
    }

    int count = 0;
    int imageWidth = 0;
    int imageHeight = 0;
    int cellWidth = 0;
    int cellHeight = 0;
    int startChar = 0;
    int fontHeight = 0;
    int fontWidth = 0;    // (0 is default)

    //
    // read font params from a file
    //
    count = fscanf(fp, "Image Width,%d\n", &imageWidth);
    assert(count == 1);

    count = fscanf(fp, "Image Height,%d\n", &imageHeight);
    assert(count == 1);

    count = fscanf(fp, "Cell Width,%d\n", &cellWidth);
    assert(count == 1);

    count = fscanf(fp, "Cell Height,%d\n", &cellHeight);
    assert(count == 1);

    count = fscanf(fp, "Start Char,%d\n", &startChar);
    assert(count == 1);

    // skip a line with font name
    int c;
    while ((c = fgetc(fp)) != '\n');

    count = fscanf(fp, "Font Height,%d\n", &fontHeight);
    assert(count == 1);

    count = fscanf(fp, "Font Width (0 is default),%d\n", &fontWidth);
    assert(count == 1);

    //
    // check params
    //
    assert(imageWidth > 0);
    assert(imageHeight > 0);
    assert(cellWidth > 0);
    assert(cellHeight > 0);
    assert(startChar > 0);
    assert(fontHeight > 0);
    assert(fontWidth >= 0);

    //
    // store params
    //
    cellWidth_  = cellWidth;
    cellHeight_ = cellHeight;
    charsInRow_ = imageWidth / cellWidth;
    charsInCol_ = imageHeight / cellHeight;
    startChar_  = startChar;

    //
    // calc properties of each character which will be used for rendering the font
    //
    const int numChars = charsInRow_ * charsInCol_;
    assert(numChars <= MAX_CHARS);

    if (chars_)
        delete[] chars_;

    chars_ = new wchar_t[numChars];
    memset(chars_, 0, sizeof(wchar_t) * numChars);


    // fill in chars array with actual chars
    for (int i = 0; i < numChars; ++i)
        chars_[i] = (wchar_t)(startChar + i);

    // read in a width of each character
    for (int i = 0; i < MAX_CHARS; ++i)
    {
        int charIdx = -1;
        int baseWidth = -1;

        count = fscanf(fp, "Char %d Base Width,%d\n", &charIdx, &baseWidth);
        assert(count == 2);
        assert(charIdx == i);
        assert(baseWidth > 0 && baseWidth < UINT8_MAX);

        widths_[i] = baseWidth;
    }

    // scale offset of the symbol's top left and bottom right corner to range [0, 1]
    // (calc texture coords)
    const float invImgWidth  = 1.0f / (float)(imageWidth);
    const float invImgHeight = 1.0f / (float)(imageHeight);
    const int cellW = cellWidth_;
    const int cellH = cellHeight_;

    for (int x = 0; x < charsInRow_; ++x)
    {
        for (int y = 0; y < charsInCol_; ++y)
        {
            const int idx = charsInCol_ * y + x;
            FontOffsets& off = offsets_[idx];

            off.tu0 = invImgWidth  * (float)(cellW * x);                // left
            off.tu1 = invImgHeight * (float)(cellW * x + widths_[idx]); // right
            off.tv0 = invImgHeight * (float)(cellH * y);                // top
            off.tv1 = invImgHeight * (float)(cellH * y + cellH);        // bottom
        }
    }

    fclose(fp);
}

} // namespace
