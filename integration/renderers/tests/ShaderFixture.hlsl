// Compile real, valid programs that intentionally violate one part of UI contract 1.
#if FIXTURE_KIND == 1
#define POSITION POSITION1
#elif FIXTURE_KIND == 2
#define b0 b1
#elif FIXTURE_KIND == 4
#define t0 t1
#elif FIXTURE_KIND == 5
#define s0 s1
#endif
#if FIXTURE_KIND == 3
cbuffer vertexBuffer : register(b0) { row_major float4x4 ProjectionMatrix; };
struct Input { float2 pos : POSITION; float4 col : COLOR0; float2 uv : TEXCOORD0; };
struct Output { float4 pos : SV_POSITION; float4 col : COLOR0; float2 uv : TEXCOORD0; };
Output main(Input input) {
    Output output;
    output.pos = mul(ProjectionMatrix, float4(input.pos, 0, 1));
    output.col = input.col; output.uv = input.uv;
    return output;
}
#elif VERTEX
#include "../Dx11/shaders/ui.vert.hlsl"
#else
#include "../Dx11/shaders/ui.frag.hlsl"
#endif
