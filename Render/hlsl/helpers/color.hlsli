//=========================================================
// Filename:  color.hlsli
// Desc:      helpers for color/texture modification
//=========================================================

//---------------------------
// GLOBALS
//---------------------------
Texture2D gTexPerlinNoise : register(t6);

//---------------------------
// convert RGB color to black-white (BW)
//---------------------------
inline float RGBtoBW(const float3 rgb)
{
	return dot(rgb, float3(0.299, 0.587, 0.114));
}

//---------------------------
// mix texture to reduce tiling
//---------------------------
float4 MixTexture(Texture2D tex, SamplerState samp, const float2 uv, const float uvScale)
{
	float s, c;
	sincos(radians(30), s, c);
	
	// rotate texture coords
	const float2 uv2 = float2(uv.x*c - uv.y*s, uv.y*c + uv.x*s);
	
	// sample textures
    float4 color0 = tex.Sample(samp, (uv  * uvScale));
    float4 color1 = tex.Sample(samp, (uv  * uvScale * 0.7) + 0.5);
	//float4 color2 = tex.Sample(samp, (uv2 * uvScale * 0.5));
    
	// get noise for lerp
    const float noise = gTexPerlinNoise.Sample(samp, uv*32.0).r;
	
	//color0 *= color1;
	//color0 *= 2.0;
	
	return lerp(color0, color1, noise);
}

//---------------------------
// convert u32 color to float4
//---------------------------
float4 UnpackColor(uint c)
{

    float r = ((c) & 0xFF)       * 0.003921f;
    float g = ((c >> 8) & 0xFF)  * 0.003921f;
    float b = ((c >> 16) & 0xFF) * 0.003921f;
    float a = ((c >> 24) & 0xFF) * 0.003921f;

    return float4(r, g, b, a);
}
