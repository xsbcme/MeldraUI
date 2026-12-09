#pragma once
#include <cstddef>
#include <exception>
#include <functional>
#include <memory>
namespace meldra::execution
{
// Accepted tasks execute exactly once, serially and in posting order. TryPost never runs the task inline.
// Rejection or an exception means the task was not accepted. The owner must keep the executor running.
class Executor
{
  public:
    using Task = std::function<void()>;
    // A retained cleanup runs on the owner after accepted work. Return true when released.
    // shutdown=true must release even a live session, before the executor thread exits.
    using Cleanup = std::function<bool(bool shutdown)>;
    Executor();
    virtual ~Executor();
    Executor(const Executor &) = delete;
    Executor &operator=(const Executor &) = delete;
    virtual bool IsCurrentThread() const noexcept = 0;
    virtual bool TryPost(Task task) = 0;
    virtual void ReportFailure(std::exception_ptr failure) noexcept = 0;
    void RegisterCleanup(Cleanup cleanup);
    // Custom executors must call this at idle boundaries and with true before stopping.
    // Requires the owner thread, no active transaction/frame, and no accepted tasks left.
    std::size_t DrainCleanups(bool shutdown = false);
    std::size_t PendingCleanups() const;

  protected:
    // A worker may retain this drainer until its thread exits, beyond the executor wrapper's lifetime.
    std::function<std::size_t(bool)> CleanupDrainer() const;

  private:
    struct CleanupState;
    std::shared_ptr<CleanupState> cleanups_;
};
} // namespace meldra::execution
