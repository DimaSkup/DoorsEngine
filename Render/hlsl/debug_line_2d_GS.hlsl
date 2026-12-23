// =================================================================================
// Filename:  debug_line_2d_GS.hlsl
// Desc:      a geometry shader for rendering 2d lines
// =================================================================================
#include "const_buffers/cb_rare_changed.hlsli"

struct GS_IN
{
    float4 posH      : SV_POSITION; // homogeneous position
    uint   color     : COLOR;
    float  width     : TEXCOORD0;
    float  dotLength : TEXCOORD1;
    float  gapLength : TEXCOORD2;
};

struct GS_OUT
{
    float4 posH      : SV_POSITION;
    uint   color     : COLOR;
    float  dist      : TEXCOORD0;
    float  dotLength : TEXCOORD1;
    float  gapLength : TEXCOORD2;
};

[maxvertexcount(4)]
void GS(line GS_IN gin[2], inout TriangleStream<GS_OUT> stream)
{
    float4 p0 = gin[0].posH;
    float4 p1 = gin[1].posH;

    // clip-space to NDC
    float2 ndc0 = p0.xy / p0.w;
    float2 ndc1 = p1.xy / p1.w;

    float2 screenSize = float2(gWindowWidth, gWindowHeight);
    
    // direction to pixel space
    float2 screenDelta = (ndc1 - ndc0) * screenSize * 0.5;

    float lineLen = length(screenDelta);
    if (lineLen < 0.001)
        return;

    float2 dir = normalize(screenDelta);

    // perpendicular direction in pixel space
    float2 normal = float2(-dir.y, dir.x);

    // half-width, converted from pixels to NDC
    float2 offsetNDC = normal * (gin[0].width / screenSize);

    //
    // convert two points into 4 points (to make 2 triangles)
    //
    GS_OUT gout;

    gout.color     = gin[0].color;
    gout.dotLength = gin[0].dotLength;
    gout.gapLength = gin[0].gapLength;

    gout.posH = p0;
    gout.posH.xy -= offsetNDC * p0.w;
    gout.dist = 0.0;
    stream.Append(gout);

    gout.posH = p0;
    gout.posH.xy += offsetNDC * p0.w;
    gout.dist = 0.0;
    stream.Append(gout);

    gout.posH = p1;
    gout.posH.xy -= offsetNDC * p1.w;
    gout.dist = lineLen;
    stream.Append(gout);

    gout.posH = p1;
    gout.posH.xy += offsetNDC * p1.w;
    gout.dist = lineLen;
    stream.Append(gout);

    stream.RestartStrip();
}
