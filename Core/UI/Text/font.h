/////////////////////////////////////////////////////////////////////////////////////////////
// Filename:     font.h
// Description:  1. this class will handle the texture for the font,
//               the font data from the text file, and the function
//               used to build vertex buffers with the font data.
//               2. the vertex buffers that hold the font data for 
//               individual sentences will be in the TextStore and
//               not inside this class.
//
// Revising:     10.06.22
/////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "../../Mesh/Vertex.h"


namespace Core
{

class Font
{
private:
    static const int MAX_CHARS = 256;

private:
    // symbol offsets on the font atlas texture
    struct FontOffsets
    {
        float tu0;
        float tu1;
        float tv0;
        float tv1;
    };

public:
    Font(const TexID fontTexId, const char* fontDataFilePath);
    ~Font();

    void SetHeight(const uint16 h);
    void SetScale(const float s);
  
    void BuildVertices(
        Core::VertexFont* vertices,
        const char* str,
        const size_t strLen,
        const float drawAtX,
        const float drawAtY) const;

    static void BuildIndices(UINT* indices, const size indicesCount);

    // Public query API
    const TexID GetTexId()  const { return fontTexId_; }
    const float GetScale()  const { return fontScale_; }
    const UINT  GetHeight() const { return fontHeight_; }

    // memory allocation
    void* operator new(size_t i);
    void operator delete(void* ptr);

private:
    // restrict a copying of this class instance
    Font(const Font&);
    Font& operator=(const Font&);

private:
    void ReadFontData(const char* fontDataFilepath);

private:
    FontOffsets offsets_[MAX_CHARS];    // texture coords of each symbol
    uint8       widths_[MAX_CHARS];     // width in pixels of each symbol
    TexID       fontTexId_;             // use this ID to get a font tex from the texture manager
    wchar_t*    chars_;                 
    float       fontScale_;              
    uint16      fontHeight_;            // the height of character in pixels

    //
    // font atlas texture data
    //
    uint8 cellWidth_;   // cell's width of a single char
    uint8 cellHeight_;  // cell's height of a single char
    uint8 startChar_;   // sequence of chars on texture begins with this symbol
    uint8 charsInRow_;
    uint8 charsInCol_;
};

} // namespace
