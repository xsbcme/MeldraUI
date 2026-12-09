"""Generate the owned Vulkan backend adaptation without changing upstream sources."""
import argparse
import hashlib
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[2]
PIN = '363085e37665bd40fa2c349f3a8625a2a3c4d285b8f5c56e652fac0c0ccef937'


def adapt(source):
    functions = re.findall(r'IMGUI_VULKAN_FUNC_MAP_MACRO\((vk\w+)\)', source)
    assert functions and len(functions) == len(set(functions))
    start = source.index('// Vulkan prototypes for use with custom loaders')
    end = source.index('// Reusable buffers used for rendering', start)
    block = source[start:end]
    block = block.replace('static bool g_FunctionsLoaded = false;', '')
    block = block.replace('static bool g_FunctionsLoaded = true;', '')
    block = block.replace('#define IMGUI_VULKAN_FUNC_DEF(func) static PFN_##func func;',
                          '#define IMGUI_VULKAN_FUNC_DEF(func)')
    block = re.sub(r'^static PFN_vkCmd(?:Begin|End)RenderingKHR[^\n]+\n', '', block, flags=re.M)
    fields = '\n'.join(f'    PFN_{name} {name} = nullptr;' for name in functions)
    macros = '\n'.join(f'#define {name} meldraVulkanDispatch->{name}' for name in functions)
    dispatch = '''// Each renderer owns its dispatch table; TLS holds only the active call scope.
#include "VulkanDispatch.h"
struct MeldraVulkanDispatch
{
    bool loaded = false;
FIELDS
#ifdef IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
    PFN_vkCmdBeginRenderingKHR beginRendering = nullptr;
    PFN_vkCmdEndRenderingKHR endRendering = nullptr;
#endif
};
static thread_local MeldraVulkanDispatch* meldraVulkanDispatch = nullptr;
MeldraVulkanDispatch* Meldra_Vulkan_CreateDispatch() { return new MeldraVulkanDispatch; }
void Meldra_Vulkan_DestroyDispatch(MeldraVulkanDispatch* dispatch) { delete dispatch; }
MeldraVulkanDispatch* Meldra_Vulkan_ExchangeDispatch(MeldraVulkanDispatch* dispatch)
{
    auto* previous = meldraVulkanDispatch;
    meldraVulkanDispatch = dispatch;
    return previous;
}
#define g_FunctionsLoaded meldraVulkanDispatch->loaded
MACROS
#ifdef IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
#define ImGuiImplVulkanFuncs_vkCmdBeginRenderingKHR meldraVulkanDispatch->beginRendering
#define ImGuiImplVulkanFuncs_vkCmdEndRenderingKHR meldraVulkanDispatch->endRendering
#endif
'''.replace('FIELDS', fields).replace('MACROS', macros)
    source = source[:start] + dispatch + block + source[end:]
    source = source.replace('IM_ASSERT(0); // FIXME-VIEWPORT: Unsupported. Need to recreate all swap chains!',
        'IM_ASSERT(!(ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)); // Adapter owns no platform viewports.')
    return '// Owned adaptation. Regenerate with tools/shaders/AdaptVulkan.py.\n' + source


def main():
    parser = argparse.ArgumentParser(__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    upstream = ROOT / 'third_party/imgui/backends/imgui_impl_vulkan.cpp'
    if hashlib.sha256(upstream.read_bytes()).hexdigest() != PIN:
        raise SystemExit('Vulkan upstream changed. Review the adaptation before updating its pin.')
    result = adapt(upstream.read_text(encoding='utf-8-sig'))
    target = ROOT / 'integration/renderers/Vulkan/src/backend/imgui_impl_vulkan.cpp'
    if args.check:
        if not target.is_file() or target.read_text(encoding='utf-8') != result:
            raise SystemExit('Vulkan dispatch adaptation is stale')
    else:
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(result, encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
