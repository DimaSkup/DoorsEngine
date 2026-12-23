////////////////////////////////////////////////////////////////////////////////////////////
// Filename:  text_mgr.h
// Desc:      a manager for work with 2D text
////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <Core/Mesh/vertex.h>
#include <Core/Mesh/vertex_buffer.h>
#include <Core/Mesh/index_buffer.h>

#include <color.h>
#include <cvector.h>
#include <string>
#include <unordered_map>

namespace Core
{

//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
class Font;

//---------------------------------------------------------
// flags for manipulations with text
//---------------------------------------------------------
enum eTextAttr
{
    TEXT_ATTR_FADE      = (1 << 0),      // text fades during the time
    TEXT_ATTR_FADE_INV  = (1 << 1),      // text appears during the time
    TEXT_ATTR_SHADOW    = (1 << 2),      // text has shadow
    TEXT_ATTR_CENTER_X  = (1 << 3),      // centered horizontally
    TEXT_ATTR_CENTER_Y  = (1 << 4),      // centered vertically
};

//---------------------------------------------------------
// which kinds of fonts we may have
//---------------------------------------------------------
enum eFontType : uint8
{
    FONT_TYPE_DEBUG = 0,
    FONT_TYPE_GAME,
    NUM_FONT_TYPES
};

//---------------------------------------------------------
// text manager
//---------------------------------------------------------
class TextMgr
{
public:

    struct SText
    {
        Color     textColor;
        Color     shadowColor;
        uint16    drawAtX;         // position of the top-left corner on the screen
        uint16    drawAtY;
        float     scale;           // scale factor for this particular text
        float     lifeTime;        // full lifetime (in seconds) of this text before complete fade
        float     currTime;        // time passed since text creation
        uint16    startIdx;        // where this particular text begins in the text pool
        uint16    length;          // how long is this text
        int8      shadowOffX;      // shadow offset by X and Y (can be both positive or negative)
        int8      shadowOffY;
        uint8     attr;            // bitmask with text attributes
        eFontType fontType;        // currently used font
    };

    struct TextPool
    {
        char pool[2048];
        int lastIdx = 0;        // last free index to push a new char into
    };

public:
    TextMgr();	
    ~TextMgr();

    // restrict a copying of this class instance
    TextMgr(const TextMgr& obj) = delete;
    TextMgr& operator=(const TextMgr& obj) = delete;

    void  InitFont(const eFontType type, const TexID fontTexId, const char* fontDataFilepath);
    void  Update(const float dt);
    void  Render();
    void  Flush();

    // push text for rendering
    void  Draw(const char* fmt, ...);
    void  Draw(const wchar_t* fmt, ...);

    // setup the text
    void  SetFontType(const eFontType type);
    void  SetPos(const int x, const int y);
    void  SetAttr(const uint8 bitMask);
    void  RemoveAttr(const uint8 bitMask);
    void  FlushAttr();

    void  SetTextColor(uint8 r, uint8 g, uint8 b, uint8 a);
    void  SetShadowColor(uint8 r, uint8 g, uint8 b, uint8 a);

    void  SetShadowOffset(const int8 x, const int8 y);
    void  SetFadeSec(const float sec);

    float GetFontScale() const;
    void  SetFontScale(const float s);
    UINT  GetFontHeight(const eFontType type) const;

private:
    size GetNumCharsToRender() const;
    size BuildVertices();
    void BuildVerticesForText(const SText& text, index& offset);
    void UpdateVB();

    void StoreText(const char* text);

    bool ResizeGpuBuffers(const int numChars);


    Vec2 ToScreenPos(const int x, const int y) const;

private:
    Font*                     fonts_[NUM_FONT_TYPES];
    SText                     tmpText_;             // serves as a template/prefab for texts
    uint32                    numCharsToRender_;

    VertexBuffer<VertexFont>  vb_;
    IndexBuffer<UINT>         ib_;
    cvector<VertexFont>       vertices_;            // raw vertices of text to push into GPU

    cvector<SText>            textsData_;
    TextPool                  textsPool_;

    std::unordered_map<std::string, std::wstring> dictionary_;  // key => localized_text
};

//---------------------------------------------------------
// global instance of the Text Manager
//---------------------------------------------------------
extern TextMgr g_Text;

} // namespace
