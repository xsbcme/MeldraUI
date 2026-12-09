#pragma once
#include <d3d11.h>
#include <meldra/renderers/Dx11Shaders.h>
namespace meldra::renderers {
struct Dx11Options {
    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *commands = nullptr;
    Dx11Shaders shaders;
};
}
