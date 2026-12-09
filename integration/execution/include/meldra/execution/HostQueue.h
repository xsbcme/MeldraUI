#pragma once
#include <meldra/execution/Executor.h>
#include <cstddef>
#include <memory>
namespace meldra::execution
{
// Construct, pump and destroy on the host UI thread. Close rejects new work and retains accepted
// work. The next idle pump closes all sessions; destruction closes and drains automatically.
class HostQueue final : public Executor
{
  public:
    using ErrorHandler = std::function<void(std::exception_ptr)>;
    explicit HostQueue(ErrorHandler errors = {});
    ~HostQueue() override;
    bool IsCurrentThread() const noexcept override;
    bool TryPost(Task task) override;
    void ReportFailure(std::exception_ptr failure) noexcept override;
    std::size_t Pump(std::size_t maximum);
    std::size_t Drain();
    void Close();
  private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
} // namespace meldra::execution
