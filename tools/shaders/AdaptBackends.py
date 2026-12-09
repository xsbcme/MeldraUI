"""Maintain owned adapters for the pinned upstream ImGui backends."""
import argparse
import hashlib
from pathlib import Path
import re
ROOT = Path(__file__).resolve().parents[2]
PINNED = {
    'Dx11': 'aa31d8f282c855e78aa41ba901ba8a2d1e0203a27535d7ae3eef9fca059d5fa0',
    'Dx12': 'b9c1681e75dc660d596d133521acf42d6c4e724bd14f3fed473047f018e50aff',
}

def adapt(api, source):
    tag = api.upper()
    source = source.replace('#include <d3dcompiler.h>', '#include <d3dcommon.h>\n#include <ShaderBackend.h>')
    source = re.sub(r'^#pragma comment\(lib, "d3dcompiler"\).*\n', '', source, flags=re.M)
    fields = '''    const void* VertexCode;
    size_t VertexCodeSize;
    const void* PixelCode;
    size_t PixelCodeSize;
    HRESULT LastError;
    const char* LastStage;
'''
    marker = 'struct ImGui_Impl' + tag + '_Data\n{\n'
    assert source.count(marker) == 1
    source = source.replace(marker, marker + fields)
    helpers = f'''
void Meldra_{api}_SetShaders(const void* vertex, size_t vertexSize, const void* pixel, size_t pixelSize)
{{
    auto* bd = ImGui_Impl{tag}_GetBackendData();
    bd->VertexCode = vertex;
    bd->VertexCodeSize = vertexSize;
    bd->PixelCode = pixel;
    bd->PixelCodeSize = pixelSize;
}}
HRESULT Meldra_{api}_LastError() {{ return ImGui_Impl{tag}_GetBackendData()->LastError; }}
const char* Meldra_{api}_LastStage() {{ return ImGui_Impl{tag}_GetBackendData()->LastStage; }}
'''
    source = source.replace('// Forward Declarations', helpers + '\n// Forward Declarations', 1)
    start = source.index('bool    ImGui_Impl' + tag + '_CreateDeviceObjects()')
    end = source.index('\n}', start) + 2
    body = source[start:end]
    if api == 'Dx11':
        a = body.index('    // By using D3DCompile()')
        b = body.index('        // Create the input layout', a)
        body = body[:a] + '''    // Programs are selected and owned by the public renderer wrapper.
    {
        if (!check(bd->pd3dDevice->CreateVertexShader(bd->VertexCode, bd->VertexCodeSize, nullptr,
                &bd->pVertexShader), "CreateVertexShader")) return false;

''' + body[b:]
        a = body.index('        if (bd->pd3dDevice->CreateInputLayout')
        b = body.index('        // Create the constant buffer', a)
        body = body[:a] + '''        if (!check(bd->pd3dDevice->CreateInputLayout(local_layout, 3, bd->VertexCode,
                bd->VertexCodeSize, &bd->pInputLayout), "CreateInputLayout")) return false;

''' + body[b:]
        a = body.index('    // Create the pixel shader')
        b = body.index('    // Create the blending setup', a)
        body = body[:a] + '''    if (!check(bd->pd3dDevice->CreatePixelShader(bd->PixelCode, bd->PixelCodeSize, nullptr,
            &bd->pPixelShader), "CreatePixelShader")) return false;

''' + body[b:]
        body = re.sub(r'(?m)^(\s*)bd->pd3dDevice->(Create\w+)\(([^\n]+)\);',
                      lambda m: m[1]+'if (!check(bd->pd3dDevice->'+m[2]+'('+m[3]+'), "'+m[2]+'")) return false;', body)
    else:
        a = body.index('    // By using D3DCompile()')
        b = body.index('    D3D12_GRAPHICS_PIPELINE_STATE_DESC', a)
        body = body[:a] + body[b:]
        a = body.index('    ID3DBlob* vertexShaderBlob;')
        b = body.index('        // Create the input layout', a)
        body = body[:a] + '''    psoDesc.VS = { bd->VertexCode, bd->VertexCodeSize };
    psoDesc.PS = { bd->PixelCode, bd->PixelCodeSize };
    {
''' + body[b:]
        a = body.index('    // Create the pixel shader')
        b = body.index('    // Create the blending setup', a)
        body = body[:a] + body[b:]
        body = body.replace('    vertexShaderBlob->Release();\n    pixelShaderBlob->Release();\n    if (result_pipeline_state != S_OK)',
                            '    if (!check(result_pipeline_state, "CreateGraphicsPipelineState"))')
        body = body.replace('    IM_ASSERT(hr == S_OK);', '    if (!check(hr, "CreateDXGIFactory1")) return false;', 1)
        body = body.replace('        bd->pd3dDevice->CreateRootSignature(', '        hr = bd->pd3dDevice->CreateRootSignature(')
        body = body.replace('        blob->Release();', '        blob->Release();\n        if (!check(hr, "CreateRootSignature")) return false;')
        body = body.replace('if (D3D12SerializeRootSignatureFn(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr) != S_OK)',
                            'if (!check(D3D12SerializeRootSignatureFn(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr), "SerializeRootSignature"))')
        body = body.replace('if (D3D12SerializeRootSignatureFn == nullptr)\n            return false;',
                            'if (D3D12SerializeRootSignatureFn == nullptr)\n            return check(E_NOINTERFACE, "ResolveSerializeRootSignature");')
        for stage in ['CreateCommandAllocator','CreateCommandList','Close','CreateFence']:
            pattern = r'(    hr = [^\n]*'+stage+r'[^\n]*\n)    IM_ASSERT\([^\n]*\);'
            body, count = re.subn(pattern, r'\1    if (!check(hr, "'+stage+r'")) return false;', body, count=1)
            assert count == 1, stage
        body = body.replace('    IM_ASSERT(bd->FenceEvent != nullptr);',
            '    if (!bd->FenceEvent) return check(HRESULT_FROM_WIN32(GetLastError()), "CreateFenceEvent");')
    marker = '    ImGui_Impl' + tag + '_Data* bd = ImGui_Impl' + tag + '_GetBackendData();\n'
    body = body.replace(marker, marker + '''    if (!bd) return false;
    bd->LastError = E_FAIL;
    bd->LastStage = "CreateDeviceObjects";
    auto check = [bd](HRESULT result, const char* stage) {
        if (SUCCEEDED(result)) return true;
        bd->LastError = result;
        bd->LastStage = stage;
        return false;
    };
''', 1)
    source = source[:start] + body + source[end:]
    return '// Owned adaptation. Regenerate with tools/shaders/AdaptBackends.py.\n' + source

def main():
    parser = argparse.ArgumentParser(__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    for api, digest in PINNED.items():
        upstream = ROOT / f'third_party/imgui/backends/imgui_impl_{api.lower()}.cpp'
        if hashlib.sha256(upstream.read_bytes()).hexdigest() != digest:
            raise SystemExit(f'{api} upstream changed. Review the adaptation before updating the pin.')
        result = adapt(api, upstream.read_text(encoding='utf-8-sig'))
        target = ROOT / f'integration/renderers/{api}/src/backend/imgui_impl_{api.lower()}.cpp'
        if args.check:
            if target.read_text(encoding='utf-8') != result:
                raise SystemExit(f'{target} differs from the generated adaptation')
        else:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(result, encoding='utf-8', newline='\n')

if __name__ == '__main__':
    main()
