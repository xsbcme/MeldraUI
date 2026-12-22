#include "../../OverlayGraphicsBackend.h"
#include <array>
#include <d3d12.h>
#include <dcomp.h>
#include <dxgi1_4.h>
#include <iomanip>
#include <meldra/renderers/Dx12.h>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <wrl/client.h>
namespace meldra::hosting::detail
{
using Microsoft::WRL::ComPtr;
namespace
{
[[noreturn]] void ThrowHresult(HRESULT result, const char *operation)
{
    std::ostringstream message;
    message << operation << " failed (HRESULT 0x" << std::hex << std::setw(8) << std::setfill('0')
            << static_cast<unsigned long>(result) << ')';
    throw std::runtime_error(message.str());
}
void Check(HRESULT result, const char *operation)
{
    if (FAILED(result))
        ThrowHresult(result, operation);
}
class D3D12OverlayBackend final : public OverlayGraphicsBackend
{
  public:
    D3D12OverlayBackend(HWND window, unsigned width, unsigned height, bool topMost)
        : width_(width), height_(height)
    {
        Check(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_)),
              "D3D12CreateDevice");
        D3D12_COMMAND_QUEUE_DESC queueDescription{};
        queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        Check(device_->CreateCommandQueue(&queueDescription, IID_PPV_ARGS(&queue_)),
              "ID3D12Device::CreateCommandQueue");
        ComPtr<IDXGIFactory4> factory;
        Check(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)), "CreateDXGIFactory2");
        DXGI_SWAP_CHAIN_DESC1 description{};
        description.Width = width_;
        description.Height = height_;
        description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        description.SampleDesc.Count = 1;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.BufferCount = FrameCount;
        description.Scaling = DXGI_SCALING_STRETCH;
        description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        ComPtr<IDXGISwapChain1> createdSwapChain;
        Check(factory->CreateSwapChainForComposition(queue_.Get(), &description, nullptr, &createdSwapChain),
              "CreateSwapChainForComposition(D3D12)");
        Check(createdSwapChain.As(&swapChain_), "QueryInterface IDXGISwapChain3");
        Check(DCompositionCreateDevice2(nullptr, IID_PPV_ARGS(&composition_)),
              "DCompositionCreateDevice2");
        Check(composition_->CreateTargetForHwnd(window, topMost ? TRUE : FALSE, &compositionTarget_),
              "IDCompositionDevice::CreateTargetForHwnd");
        Check(composition_->CreateVisual(&visual_), "IDCompositionDevice::CreateVisual");
        Check(visual_->SetContent(swapChain_.Get()), "IDCompositionVisual::SetContent");
        Check(compositionTarget_->SetRoot(visual_.Get()), "IDCompositionTarget::SetRoot");
        Check(composition_->Commit(), "IDCompositionDevice::Commit");

        D3D12_DESCRIPTOR_HEAP_DESC rtvDescription{};
        rtvDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvDescription.NumDescriptors = FrameCount;
        Check(device_->CreateDescriptorHeap(&rtvDescription, IID_PPV_ARGS(&rtvHeap_)),
              "CreateDescriptorHeap(RTV)");
        rtvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        CreateBackBuffers();

        D3D12_DESCRIPTOR_HEAP_DESC srvDescription{};
        srvDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        srvDescription.NumDescriptors = SrvDescriptorCount;
        srvDescription.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        Check(device_->CreateDescriptorHeap(&srvDescription, IID_PPV_ARGS(&srvHeap_)),
              "CreateDescriptorHeap(SRV)");
        srvDescriptorSize_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        for (UINT i = 0; i < FrameCount; ++i)
            Check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators_[i])),
                  "CreateCommandAllocator");
        Check(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocators_[0].Get(), nullptr,
                                         IID_PPV_ARGS(&commandList_)),
              "CreateCommandList");
        Check(commandList_->Close(), "ID3D12GraphicsCommandList::Close");
        Check(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "CreateFence");
        fenceEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!fenceEvent_)
            throw std::runtime_error("CreateEventW failed for overlay fence");

        renderers::Dx12Options options;
        options.device = device_.Get();
        options.queue = queue_.Get();
        options.srvHeap = srvHeap_.Get();
        options.framesInFlight = FrameCount;
        options.targetFormat = DXGI_FORMAT_B8G8R8A8_UNORM;
        options.allocate = [this](D3D12_CPU_DESCRIPTOR_HANDLE &cpu, D3D12_GPU_DESCRIPTOR_HANDLE &gpu) {
            AllocateDescriptor(cpu, gpu);
        };
        options.release = [this](D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE gpu) {
            ReleaseDescriptor(gpu);
        };
        renderer_ = std::make_unique<renderers::Dx12>(std::move(options));
    }
    ~D3D12OverlayBackend() override
    {
        try
        {
            WaitForGpu();
        }
        catch (...)
        {
        }
        renderer_.reset();
        if (fenceEvent_)
            CloseHandle(fenceEvent_);
        fence_.Reset();
        commandList_.Reset();
        for (auto &allocator : commandAllocators_)
            allocator.Reset();
        for (auto &buffer : backBuffers_)
            buffer.Reset();
        rtvHeap_.Reset();
        srvHeap_.Reset();
        visual_.Reset();
        compositionTarget_.Reset();
        composition_.Reset();
        swapChain_.Reset();
        queue_.Reset();
        device_.Reset();
    }
    void Resize(unsigned width, unsigned height) override
    {
        if (width == 0 || height == 0 || (width == width_ && height == height_))
            return;
        WaitForGpu();
        for (auto &buffer : backBuffers_)
            buffer.Reset();
        Check(swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0),
              "IDXGISwapChain::ResizeBuffers(D3D12)");
        width_ = width;
        height_ = height;
        backBufferStates_.fill(D3D12_RESOURCE_STATE_COMMON);
        frameIndex_ = 0;
        CreateBackBuffers();
    }
    void Render(const graphics::RenderFrame &frame) override
    {
        const UINT slot = frameIndex_;
        if (fenceValues_[slot] != 0 && fence_->GetCompletedValue() < fenceValues_[slot])
        {
            Check(fence_->SetEventOnCompletion(fenceValues_[slot], fenceEvent_), "ID3D12Fence::SetEventOnCompletion");
            if (WaitForSingleObject(fenceEvent_, INFINITE) != WAIT_OBJECT_0)
                throw std::runtime_error("Timed out waiting for overlay D3D12 frame slot");
        }
        Check(commandAllocators_[slot]->Reset(), "ID3D12CommandAllocator::Reset");
        Check(commandList_->Reset(commandAllocators_[slot].Get(), nullptr), "ID3D12GraphicsCommandList::Reset");
        ID3D12DescriptorHeap *heaps[]{srvHeap_.Get()};
        commandList_->SetDescriptorHeaps(1, heaps);
        const UINT backBuffer = swapChain_->GetCurrentBackBufferIndex();
        ID3D12Resource *buffer = backBuffers_[backBuffer].Get();
        if (backBufferStates_[backBuffer] != D3D12_RESOURCE_STATE_RENDER_TARGET)
        {
            Transition(buffer, backBufferStates_[backBuffer], D3D12_RESOURCE_STATE_RENDER_TARGET);
            backBufferStates_[backBuffer] = D3D12_RESOURCE_STATE_RENDER_TARGET;
        }
        D3D12_CPU_DESCRIPTOR_HANDLE rtv = RtvHandle(backBuffer);
        constexpr float transparent[4]{0, 0, 0, 0};
        commandList_->ClearRenderTargetView(rtv, transparent, 0, nullptr);
        commandList_->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        D3D12_VIEWPORT viewport{0, 0, static_cast<float>(width_), static_cast<float>(height_), 0, 1};
        D3D12_RECT scissor{0, 0, static_cast<LONG>(width_), static_cast<LONG>(height_)};
        commandList_->RSSetViewports(1, &viewport);
        commandList_->RSSetScissorRects(1, &scissor);
        renderer_->Render(frame, commandList_.Get());
        Transition(buffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
        backBufferStates_[backBuffer] = D3D12_RESOURCE_STATE_PRESENT;
        Check(commandList_->Close(), "ID3D12GraphicsCommandList::Close");
        ID3D12CommandList *lists[]{commandList_.Get()};
        queue_->ExecuteCommandLists(1, lists);
        Check(swapChain_->Present(1, 0), "IDXGISwapChain::Present(D3D12)");
        Check(queue_->Signal(fence_.Get(), ++fenceValue_), "ID3D12CommandQueue::Signal");
        fenceValues_[slot] = fenceValue_;
        frameIndex_ = (slot + 1) % FrameCount;
    }

  private:
    static constexpr UINT FrameCount = 2;
    static constexpr UINT SrvDescriptorCount = 1024;
    void CreateBackBuffers()
    {
        for (UINT i = 0; i < FrameCount; ++i)
        {
            Check(swapChain_->GetBuffer(i, IID_PPV_ARGS(&backBuffers_[i])), "IDXGISwapChain::GetBuffer(D3D12)");
            device_->CreateRenderTargetView(backBuffers_[i].Get(), nullptr, RtvHandle(i));
        }
    }
    D3D12_CPU_DESCRIPTOR_HANDLE RtvHandle(UINT index) const
    {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += static_cast<SIZE_T>(index) * rtvDescriptorSize_;
        return handle;
    }
    void AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE &cpu, D3D12_GPU_DESCRIPTOR_HANDLE &gpu)
    {
        UINT index = 0;
        if (!freeDescriptors_.empty())
        {
            index = freeDescriptors_.back();
            freeDescriptors_.pop_back();
        }
        else if (nextDescriptor_ < SrvDescriptorCount)
            index = nextDescriptor_++;
        else
            throw std::runtime_error("Overlay D3D12 SRV descriptor heap is exhausted");
        cpu = srvHeap_->GetCPUDescriptorHandleForHeapStart();
        cpu.ptr += static_cast<SIZE_T>(index) * srvDescriptorSize_;
        gpu = srvHeap_->GetGPUDescriptorHandleForHeapStart();
        gpu.ptr += static_cast<UINT64>(index) * srvDescriptorSize_;
    }
    void ReleaseDescriptor(D3D12_GPU_DESCRIPTOR_HANDLE gpu)
    {
        const D3D12_GPU_DESCRIPTOR_HANDLE start = srvHeap_->GetGPUDescriptorHandleForHeapStart();
        if (gpu.ptr < start.ptr || gpu.ptr - start.ptr >= static_cast<UINT64>(SrvDescriptorCount) * srvDescriptorSize_)
            return;
        freeDescriptors_.push_back(static_cast<UINT>((gpu.ptr - start.ptr) / srvDescriptorSize_));
    }
    void Transition(ID3D12Resource *resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
    {
        if (before == after)
            return;
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = resource;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = before;
        barrier.Transition.StateAfter = after;
        commandList_->ResourceBarrier(1, &barrier);
    }
    void WaitForGpu()
    {
        if (!queue_ || !fence_ || !fenceEvent_)
            return;
        Check(queue_->Signal(fence_.Get(), ++fenceValue_), "ID3D12CommandQueue::Signal(WaitForGpu)");
        if (fence_->GetCompletedValue() < fenceValue_)
        {
            Check(fence_->SetEventOnCompletion(fenceValue_, fenceEvent_), "ID3D12Fence::SetEventOnCompletion");
            if (WaitForSingleObject(fenceEvent_, INFINITE) != WAIT_OBJECT_0)
                throw std::runtime_error("Timed out waiting for overlay D3D12 GPU work");
        }
        fenceValues_.fill(0);
    }
    unsigned width_ = 0;
    unsigned height_ = 0;
    UINT frameIndex_ = 0;
    UINT nextDescriptor_ = 0;
    UINT rtvDescriptorSize_ = 0;
    UINT srvDescriptorSize_ = 0;
    UINT64 fenceValue_ = 0;
    std::array<UINT64, FrameCount> fenceValues_{};
    std::array<D3D12_RESOURCE_STATES, FrameCount> backBufferStates_{D3D12_RESOURCE_STATE_COMMON,
                                                                   D3D12_RESOURCE_STATE_COMMON};
    std::array<ComPtr<ID3D12Resource>, FrameCount> backBuffers_;
    std::array<ComPtr<ID3D12CommandAllocator>, FrameCount> commandAllocators_;
    std::vector<UINT> freeDescriptors_;
    ComPtr<ID3D12Device> device_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<IDXGISwapChain3> swapChain_;
    ComPtr<IDCompositionDevice> composition_;
    ComPtr<IDCompositionTarget> compositionTarget_;
    ComPtr<IDCompositionVisual> visual_;
    ComPtr<ID3D12DescriptorHeap> rtvHeap_;
    ComPtr<ID3D12DescriptorHeap> srvHeap_;
    ComPtr<ID3D12GraphicsCommandList> commandList_;
    ComPtr<ID3D12Fence> fence_;
    HANDLE fenceEvent_ = nullptr;
    std::unique_ptr<renderers::Dx12> renderer_;
};
} // namespace
std::unique_ptr<OverlayGraphicsBackend> CreateOverlayGraphicsBackend(HWND window, unsigned width, unsigned height,
                                                                       bool topMost)
{
    return std::make_unique<D3D12OverlayBackend>(window, width, height, topMost);
}
} // namespace meldra::hosting::detail
