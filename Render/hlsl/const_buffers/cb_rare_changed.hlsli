//==================================================================================
// const buffer: container for rare changed params
//==================================================================================
#ifndef CB_RARE_CHANGED_HLSLI
#define CB_RARE_CHANGED_HLSLI

cbuffer cbRareChanged : register(b6)
{
    // some flags for controlling the rendering process and
    // params which are changed very rarely

    matrix  gWorldViewOrtho;

    float3  gSkyboxOffset;          // offset relatively to the camera
    
    float   gWindowWidth;
    float   gWindowHeight;
    float   gTexelSizeX;
    float   gTexelSizeY;
    
	int     gDebugType;
    int     gTurnOnFlashLight;    // turn on/off the flashlight
	int     gAlphaClipping;       // turn on/off alpha clipping
};

#endif
