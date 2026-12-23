//==================================================================================
// const buffer: container for rare changed params
//==================================================================================

cbuffer cbRareChanged : register(b6)
{
    // some flags for controlling the rendering process and
    // params which are changed very rarely

    matrix  gWorldViewOrtho;
    
    float   gWindowWidth;
    float   gWindowHeight;
    float   gTexelSizeX;
    float   gTexelSizeY;
    
	int     gDebugType;
    int     gTurnOnFlashLight;    // turn on/off the flashlight
	int     gAlphaClipping;       // turn on/off alpha clipping
};
