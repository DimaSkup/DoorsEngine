// =================================================================================
// Filename: text_mgr.cpp
// Created:  04.07.22
// =================================================================================
#include <CoreCommon/pch.h>
#include "text_mgr.h"
#include "font.h"
#include "text_conv.h"
#include <Texture/texture_mgr.h>
#include <Render/CRender.h>
#pragma warning (disable : 4996)


namespace Core
{
//---------------------------------------------------------
// a global instance of the text manager (I don't give a fuck)
//---------------------------------------------------------
TextMgr g_Text;

//---------------------------------------------------------
// constructor / destructor
//---------------------------------------------------------
TextMgr::TextMgr() : numCharsToRender_(0)
{
    memset(fonts_, 0, sizeof(fonts_));

    // set initial values for the "text template"
    memset(&tmpText_, 0, sizeof(tmpText_));

    SetTextColor(255, 255, 255, 255);
    SetShadowColor(255, 255, 255, 255);
    SetPos(0, 0);
    SetFontScale(1.0f);
    SetShadowOffset(2, 2);
    SetFontType(FONT_TYPE_DEBUG);
}

TextMgr::~TextMgr() 
{
    for (int i = 0; i < ARRAYSIZE(fonts_); ++i)
        SafeDelete(fonts_[i]);
}

//---------------------------------------------------------
// Desc:  initialize a font
// Args:  type             - which kind of fonts we want to init
//        fontTexId        - which texture to use for this font
//        fontDataFilepath - a path to file with data to init this font 
//---------------------------------------------------------
void TextMgr::InitFont(
    const eFontType type,
    const TexID fontTexId,
    const char* fontDataFilepath)
{
    assert(type >= 0 && type < NUM_FONT_TYPES);
    assert(fontTexId != INVALID_TEX_ID);
    assert(fontDataFilepath && fontDataFilepath[0] != '\0');

    assert(fonts_[type] == nullptr && "the font is already initialized!");
    fonts_[type] = new Font(fontTexId, fontDataFilepath);
}

//---------------------------------------------------------
// Desc:   1. update the dynamic text (for instance: faded text)
//         2. update the vertex buffer with new text's vertices
//---------------------------------------------------------
void TextMgr::Update(const float dt)
{
    vertices_.clear();
    numCharsToRender_ = (uint32)GetNumCharsToRender();
    UpdateVB();
    Flush();    // data already is on GPU so we can reset temp arrays
}

//---------------------------------------------------------
// draw text onto the screen
//---------------------------------------------------------
void TextMgr::Render()
{

    if (numCharsToRender_ == 0)
        return;

    Font* pFont = fonts_[tmpText_.fontType];
    assert(pFont);

    const TexID fontTexId = pFont->GetTexId();
    ID3D11ShaderResourceView* pSRV = Core::g_TextureMgr.GetTexSRV(fontTexId);

    // bind the font texture to the pipeline
    Render::g_Render.SetTexturesPS(Render::TEX_SLOT_FONT, 1, &pSRV);

    const uint32 indexCount = (uint32)numCharsToRender_ * 6;      // num_chars * num_indices_per_char
    const uint32 startIndexLocation = 0;
    const uint32 baseVertexLocation = 0;

    // render the font onto the screen
    Render::g_Render.RenderFont(vb_.GetAddrOf(),
                                ib_.Get(),
                                indexCount,
                                startIndexLocation,
                                baseVertexLocation,
                                sizeof(Core::VertexFont));


}

//---------------------------------------------------------
// Desc:  push a text string to render (all sentencesare accumulated during
//        calls of Text... methods, so later we will render them all at once)
// NOTE:  if input fmt begins with '$' then we consider it as a key to some
//        localized string, in another case we use as a formatter for variadic args
//---------------------------------------------------------
void TextMgr::Draw(const char* fmt, ...)
{
    assert(fmt && fmt[0] != '\0');

    // it's a key to a localized string
    if (fmt[0] == '$')
    {
        const auto& it = dictionary_.find(fmt);

        if (it == dictionary_.end())
            Draw(L"WTF, DUDE, NO VALUE BY KEY: %s", fmt);
        else
            Draw(it->second.c_str());
    }

    else
    {
        va_list args;
        va_start(args, fmt);

        char buf[512];
        vsnprintf(buf, sizeof(buf), fmt, args);

        StoreText(buf);

        va_end(args);
    }
}

//---------------------------------------------------------
// Desc:  push a text string to render (all sentencesare accumulated during
//        calls of Text... methods, so later we will render them all at once)
//---------------------------------------------------------
void TextMgr::Draw(const wchar_t* fmt, ...)
{
    assert(fmt && fmt[0] != L'\0');

    va_list args;
    va_start(args, fmt);

    // handle the formatted string
    wchar_t srcStr[512];
    _vsnwprintf(srcStr, sizeof(srcStr), fmt, args);

    // convert string
    uint8 dstStr[512];
    Utf16ToWin1251(srcStr, dstStr, sizeof(dstStr));

    StoreText((const char*)dstStr);

    va_end(args);
}


//*****************************************************************************
//*****************************************************************************
//*****************************************************************************


//*****************************************************************************
// NOTE: all the text after some of these functions will use this values of property,
//       until we won't change a it to another one
//
// so when we set font (TextMgr::SetFont) set use the same font for all the text after this call,
// when we set text color we will use the same color for all the text, and so on
//*****************************************************************************

//---------------------------------------------------------
// setup the current font
//---------------------------------------------------------
void TextMgr::SetFontType(const eFontType type)
{
    assert(type >= 0 && type < NUM_FONT_TYPES);
    tmpText_.fontType = type;
}

//---------------------------------------------------------
// setup position (top-left corner) for the text
//---------------------------------------------------------
void TextMgr::SetPos(const int x, const int y)
{
    tmpText_.drawAtX = x;
    tmpText_.drawAtY = y;
}

//---------------------------------------------------------
// apply some text attributes by input bitmask (look at the eTextAttr enumeration)
// (using a bitmask we can set multiple attributes at the same time)
//---------------------------------------------------------
void TextMgr::SetAttr(const uint8 mask)
{
    tmpText_.attr |= mask;
}

//---------------------------------------------------------
// remove some text attribytes by input bitmask (look at the eTextAttr enumeration)
// (using a bitmask we can remove multiple attributes at the same time)
//---------------------------------------------------------
void TextMgr::RemoveAttr(const uint8 mask)
{
    tmpText_.attr &= ~(mask);
}

//---------------------------------------------------------
// reset the bitmask with text attributes (remove all the attributes)
//---------------------------------------------------------
void TextMgr::FlushAttr()
{
    tmpText_.attr = 0;
}

//---------------------------------------------------------
// setup foreground (symbols) color
//---------------------------------------------------------
void TextMgr::SetTextColor(uint8 r, uint8 g, uint8 b, uint8 a)
{
    tmpText_.textColor.r = r;
    tmpText_.textColor.g = g;
    tmpText_.textColor.b = b;
    tmpText_.textColor.a = a;
}

//---------------------------------------------------------
// setup a color of text shadow
//---------------------------------------------------------
void TextMgr::SetShadowColor(uint8 r, uint8 g, uint8 b, uint8 a)
{
    tmpText_.shadowColor.r = r;
    tmpText_.shadowColor.g = g;
    tmpText_.shadowColor.b = b;
    tmpText_.shadowColor.a = a;
}

//---------------------------------------------------------
// setup an offset of the shadow relatively to the text 
//---------------------------------------------------------
void TextMgr::SetShadowOffset(const int8 x, const int8 y)
{
    tmpText_.shadowOffX = x;
    tmpText_.shadowOffY = y;
}

//---------------------------------------------------------
// setup text's fading time in seconds
//---------------------------------------------------------
void TextMgr::SetFadeSec(const float sec)
{
    if (sec <= 0.0f)
    {
        LogErr(LOG, "seconds can't be <= 0 (your sec: %f)", sec);
        return;
    }

    tmpText_.lifeTime = sec;
}

//---------------------------------------------------------
// clear all the temp data arrays used for the text rendering in the prev frame
//---------------------------------------------------------
void TextMgr::Flush()
{
    textsData_.clear();
    textsPool_.lastIdx = 0;
}

//---------------------------------------------------------
// get/set scale for current font (it affects both text and its shadows)
//---------------------------------------------------------
void TextMgr::SetFontScale(const float s)
{
    tmpText_.scale = s;
}

float TextMgr::GetFontScale() const
{
    return tmpText_.scale;
}

//---------------------------------------------------------
// return a height in pixels of the font by input type
//---------------------------------------------------------
UINT TextMgr::GetFontHeight(const eFontType type) const
{
    assert(type >= 0 && type < NUM_FONT_TYPES);
    assert(fonts_[type]);
    return fonts_[type]->GetHeight();
}


//*****************************************************************************
//                           PRIVATE HELPERS
//*****************************************************************************

//---------------------------------------------------------
// call it after pushing all the text sentences to render;
// rebuild vertices for each pushed symbol and update the related vertex buffer
//---------------------------------------------------------
void TextMgr::UpdateVB()
{
    // we have no text to render
    if (numCharsToRender_ == 0)
        return;

    const int vertsPerChar = 4;
    const int numVerts = numCharsToRender_ * vertsPerChar;

    vertices_.resize(numVerts);
    vertices_.fill_zeros();     //memset(vertices_.data(), 0, sizeof(Core::VertexFont) * vertices_.capacity());


    // do we need to resize VB/IB buffers?
    if (numVerts > vb_.GetVertexCount())
    {
        if (!ResizeGpuBuffers(numCharsToRender_))
        {
            LogErr(LOG, "can't resize GPU buffers");
            return;
        }
    }

    const index numVertices = BuildVertices();
    assert(numVerts == numVertices);
    vb_.UpdateDynamic(vertices_.data(), numVertices);
}

//---------------------------------------------------------
// calc a number of all the symbols to render (for this frame)
//---------------------------------------------------------
size TextMgr::GetNumCharsToRender() const
{
    size count = 0;

    for (const SText& text : textsData_)
    {
        count += text.length;

        // technically, shadow is a separate sentence, which is drawn before
        // (and this way behind) the text, so count its chars as well
        if (text.attr & TEXT_ATTR_SHADOW)
            count += text.length;
    }

    return count;
}

//---------------------------------------------------------
// Desc:  resize the GPU buffers to be able to contain vertices and indices
//        for input number of characters
//---------------------------------------------------------
bool TextMgr::ResizeGpuBuffers(const int numChars)
{
    assert(numChars > 0);

    const int VB_SIZE   = numChars * 4;  // 4 vertices per quad
    const int IB_SIZE   = numChars * 6;  // 6 indices per quad
    const bool bDynamicBuf = false;
    cvector<UINT> indices(IB_SIZE, 0);

    // init an empty buffer since we will update it later anyway
    if (!vb_.InitEmpty(VB_SIZE))
    {
        LogErr(LOG, "can't create VB");
        return false;
    }

    // init a common index buffer for sentences
    Font::BuildIndices(indices.data(), IB_SIZE);
    
    if (!ib_.Init(indices.data(), IB_SIZE, bDynamicBuf))
    {
        LogErr(LOG, "can't create IB");
        return false;
    }

    return true;
}

//---------------------------------------------------------
// Desc:  build vertices for each symbol of each sentence
//        and push them into transient array of raw vertices
//---------------------------------------------------------
size TextMgr::BuildVertices()
{
    index offset = 0;

    for (const SText& text : textsData_)
        BuildVerticesForText(text, offset);

    return offset;
}

//---------------------------------------------------------
// Desc:    build vertices for input text
// Output:  offset - accumulate here the number of all the raw vertices to render
//---------------------------------------------------------
void TextMgr::BuildVerticesForText(const SText& text, index& offset)  
{
    const size numVertsPerChar = 4;
    const size numVertices     = text.length * numVertsPerChar;
    const Vec2 drawAt          = ToScreenPos(text.drawAtX, text.drawAtY);

    Font* pFont = fonts_[text.fontType];
    assert(pFont);

    const char* str = textsPool_.pool + text.startIdx;

    // build vertices for text's shadow
    if (text.attr & TEXT_ATTR_SHADOW)
    {
        pFont->BuildVertices(
            vertices_.data() + offset,    // push vertices starting from here
            str,
            text.length,
            drawAt.x + (float)text.shadowOffX,
            drawAt.y + (float)text.shadowOffY);

        // setup shadow's color
        for (index i = offset; i < offset + numVertices; ++i)
            vertices_[i].color = text.shadowColor.rgba;

        offset += numVertices;
    }

    // build vertices for the text by itself
    pFont->BuildVertices(
        vertices_.data() + offset,    // push vertices starting from here
        str,
        text.length,
        drawAt.x,
        drawAt.y);

    // setup text's color
    for (index i = offset; i < offset + numVertices; ++i)
        vertices_[i].color = text.textColor.rgba;

    offset += numVertices;
}

//---------------------------------------------------------
// store the text so later we will draw it when call TextMgr::Render()
//---------------------------------------------------------
void TextMgr::StoreText(const char* str)
{
    assert(str && str[0] != '\0');

    const size_t len = strlen(str);
    assert(len < UINT16_MAX);

    // can we push this text into the pool?
    if (textsPool_.lastIdx + len > sizeof(textsPool_.pool))
    {
        LogErr(LOG, "can't push a string for rendering: %s", str);
        return;
    }

    // store text's properties
    textsData_.push_back(tmpText_);
    SText& data = textsData_.back();

    data.startIdx = textsPool_.lastIdx;
    data.length = (uint16)len;

    // store the text by itself (append the text into the pool)
    strncpy(textsPool_.pool + textsPool_.lastIdx, str, len);
    textsPool_.lastIdx += (int)len;
}

//---------------------------------------------------------
// convert input 2D coords into screen space
//---------------------------------------------------------
Vec2 TextMgr::ToScreenPos(const int x, const int y) const
{
    return Vec2 { (float)(-(Render::g_Render.GetWndWidth()  >> 1) + x),
                  (float)(+(Render::g_Render.GetWndHeight() >> 1) - y) };
}

} // namespace
