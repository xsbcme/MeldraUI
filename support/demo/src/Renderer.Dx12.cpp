#include "Renderer.h"
#include <array>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <meldra/renderers/Dx12.h>
#include <vector>
#include <wrl/client.h>
namespace meldra::demo
{
using Microsoft::WRL::ComPtr;
namespace
{
class Dx12 final : public Renderer
{
  public:
    ~Dx12() override
    {
        try
        {
            WaitIdle();
        }
        catch (...)
        {
        }
        uiRenderer_.reset();
        if (event_)
            CloseHandle(event_);
    }
    void Initialize(HWND window, bool software) override
    {
        ComPtr<IDXGIFactory4> factory;
        Check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "Create DXGI factory");
        ComPtr<IDXGIAdapter> adapter;
        if (software)
            Check(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)), "Get DX12 WARP adapter");
        HRESULT result = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_));
        if (FAILED(result) && !software)
        {
            Check(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)), "Get fallback adapter");
            result = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_));
        }
        Check(result, "Create DX12 device");
        D3D12_COMMAND_QUEUE_DESC queueDesc{};
        Check(device_->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue_)), "Create DX12 queue");
        Check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator_)),
              "Create allocator");
        Check(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator_.Get(), nullptr,
                                         IID_PPV_ARGS(&commands_)),
              "Create command list");
        Check(commands_->Close(), "Close command list");
        Check(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "Create fence");
        event_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event_)
            throw std::runtime_error("Create DX12 fence event failed");
        D3D12_DESCRIPTOR_HEAP_DESC heap{};
        heap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heap.NumDescriptors = 2;
        Check(device_->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&rtv_)), "Create RTV heap");
        heap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heap.NumDescriptors = 64;
        heap.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        Check(device_->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&srv_)), "Create SRV heap");
        for (unsigned i = 0; i < 64; ++i)
            freeDescriptors_.push_back(63 - i);
        descriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.BufferCount = 2;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.SampleDesc.Count = 1;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        ComPtr<IDXGISwapChain1> swap;
        Check(factory->CreateSwapChainForHwnd(queue_.Get(), window, &desc, nullptr, nullptr, &swap),
              "Create DX12 swapchain");
        Check(swap.As(&swap_), "Query DX12 swapchain");
        factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
        CreateTargets();
        renderers::Dx12Options info{};
        info.device = device_.Get();
        info.queue = queue_.Get();
        info.framesInFlight = 2;
        info.targetFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        info.srvHeap = srv_.Get();
        info.allocate = [this](D3D12_CPU_DESCRIPTOR_HANDLE &cpu, D3D12_GPU_DESCRIPTOR_HANDLE &gpu) {
            auto &self = *this;
            if (self.freeDescriptors_.empty())
                throw std::runtime_error("Demo descriptor heap exhausted");
            unsigned index = self.freeDescriptors_.back();
            self.freeDescriptors_.pop_back();
            cpu = self.srv_->GetCPUDescriptorHandleForHeapStart();
            cpu.ptr += index * self.descriptorSize_;
            gpu = self.srv_->GetGPUDescriptorHandleForHeapStart();
            gpu.ptr += index * self.descriptorSize_;
        };
        info.release = [this](D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE) {
            auto &self = *this;
            auto index = static_cast<unsigned>(
                (cpu.ptr - self.srv_->GetCPUDescriptorHandleForHeapStart().ptr) / self.descriptorSize_);
            self.freeDescriptors_.push_back(index);
        };
        uiRenderer_ = std::make_unique<renderers::Dx12>(std::move(info));
    }
    void Resize(unsigned width, unsigned height) override
    {
        WaitIdle();
        for (auto &t : targets_)
            t.Reset();
        Check(swap_->ResizeBuffers(2, width, height, DXGI_FORMAT_UNKNOWN, 0), "Resize DX12");
        CreateTargets();
    }
    bool NewFrame() override
    {
        WaitIdle();
        return true;
    }
    void Render(const graphics::RenderFrame &data) override
    {
        Check(allocator_->Reset(), "Reset DX12 allocator");
        Check(commands_->Reset(allocator_.Get(), nullptr), "Reset DX12 commands");
        unsigned index = swap_->GetCurrentBackBufferIndex();
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = targets_[index].Get();
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        commands_->ResourceBarrier(1, &barrier);
        auto rtv = rtv_->GetCPUDescriptorHandleForHeapStart();
        rtv.ptr += index * device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        constexpr float clear[]{0.025f, 0.025f, 0.035f, 1};
        commands_->ClearRenderTargetView(rtv, clear, 0, nullptr);
        commands_->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        auto *srv = srv_.Get();
        commands_->SetDescriptorHeaps(1, &srv);
        uiRenderer_->Render(data, commands_.Get());
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        commands_->ResourceBarrier(1, &barrier);
        Check(commands_->Close(), "Close DX12 commands");
        ID3D12CommandList *list = commands_.Get();
        queue_->ExecuteCommandLists(1, &list);
        Check(swap_->Present(1, 0), "Present DX12");
        Check(queue_->Signal(fence_.Get(), ++fenceValue_), "Signal DX12 fence");
    }

  private:
    // Deliberately one submission in flight: simple, predictable internal comparison host.
    void WaitIdle()
    {
        if (!queue_ || !fence_ || !event_)
            return;
        Check(queue_->Signal(fence_.Get(), ++fenceValue_), "Signal idle fence");
        if (fence_->GetCompletedValue() < fenceValue_)
        {
            Check(fence_->SetEventOnCompletion(fenceValue_, event_), "Wait DX12 fence");
            if (WaitForSingleObject(event_, 30000) != WAIT_OBJECT_0)
                throw std::runtime_error("DX12 GPU timeout");
        }
    }
    void CreateTargets()
    {
        auto handle = rtv_->GetCPUDescriptorHandleForHeapStart();
        auto stride = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        for (unsigned i = 0; i < 2; ++i)
        {
            Check(swap_->GetBuffer(i, IID_PPV_ARGS(&targets_[i])), "Get DX12 backbuffer");
            device_->CreateRenderTargetView(targets_[i].Get(), nullptr, handle);
            handle.ptr += stride;
        }
    }
    std::unique_ptr<renderers::Dx12> uiRenderer_;
    HANDLE event_ = nullptr;
    UINT64 fenceValue_ = 0;
    unsigned descriptorSize_ = 0;
    std::vector<unsigned> freeDescriptors_;
    ComPtr<ID3D12Device> device_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<ID3D12CommandAllocator> allocator_;
    ComPtr<ID3D12GraphicsCommandList> commands_;
    ComPtr<ID3D12Fence> fence_;
    ComPtr<IDXGISwapChain3> swap_;
    ComPtr<ID3D12DescriptorHeap> rtv_, srv_;
    std::array<ComPtr<ID3D12Resource>, 2> targets_;
};
} // namespace
std::unique_ptr<Renderer> CreateRenderer()
{
    return std::make_unique<Dx12>();
}
} // namespace meldra::demo
