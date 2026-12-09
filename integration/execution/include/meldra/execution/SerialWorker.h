#pragma once
#include <meldra/execution/Executor.h>
#include <memory>
namespace meldra::execution
{
// Owns a worker. Shutdown rejects new tasks, drains accepted tasks and joins off-worker.
class SerialWorker final : public Executor
{
  public:
    using ErrorHandler = std::function<void(std::exception_ptr)>;
    explicit SerialWorker(ErrorHandler errors = {});
    ~SerialWorker() override;
    bool IsCurrentThread() const noexcept override;
    bool TryPost(Task task) override;
    void ReportFailure(std::exception_ptr failure) noexcept override;
    void Shutdown();
  private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
