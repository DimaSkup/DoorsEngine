// =================================================================================
// Filename:      adapter_reader.h
// Description:   a container for DXGI factory, adapters and outputs
// 
// Created:       21.10.22
// =================================================================================
#pragma once

#include <cvector.h>

/////////////////////////////
// LINKING
/////////////////////////////
#pragma comment (lib, "dxgi.lib")

/////////////////////////////
// INCLUDES
/////////////////////////////
#include <dxgi.h>	// a DirectX graphic interface header


namespace Render
{

class AdapterReader
{
public:
    AdapterReader() {};

    static void          EnumerateAdapters     (cvector<IDXGIAdapter*>& outAdapters);
    static IDXGIAdapter* FindAnySuitableAdapter(const cvector<IDXGIAdapter*>& adapters);
};

} // namespace Core
