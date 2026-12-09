#include <future>
#include <meldra/execution/SerialWorker.h>
#include <meldra/renderers/Dx11.h>

int main()
{
    meldra::execution::SerialWorker worker;
    std::promise<int> result;
    auto completed = result.get_future();
    if (!worker.TryPost([&] { result.set_value(worker.IsCurrentThread() ? 42 : 0); }))
        return 1;
    const auto value = completed.get();
    worker.Shutdown();
    const auto shaders = meldra::renderers::Dx11::BuiltinShaders();
    return value == 42 && !shaders.vertex.empty() && !shaders.pixel.empty() ? 0 : 1;
}
