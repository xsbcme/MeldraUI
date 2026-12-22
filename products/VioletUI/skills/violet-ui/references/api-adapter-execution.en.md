# VioletUI 0.14.0 · Execution and worker thread

[中文](api-adapter-execution.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- Executor contract, host queue, UiSession and optional SerialWorker; not every product declares this module.

## meldra/execution/Executor.h

```cpp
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
```

## meldra/execution/HostQueue.h

```cpp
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
```

## meldra/execution/SerialWorker.h

```cpp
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
```

## meldra/execution/UiSession.h

```cpp
#pragma once
#include <meldra/execution/Executor.h>
#include <meldra/runtime/Runtime.h>
#include <future>
#include <memory>
namespace meldra::execution
{
// Create on the executor thread. Every transaction and Close completes on that thread.
// Keep the executor alive and pumping until Close completes successfully. Abandoned sessions are
// retained by the executor and cleaned at its next idle drain, including after a rejected close.
class UiSession
{
  public:
    using Transaction = std::function<void(Runtime &)>;
    explicit UiSession(std::shared_ptr<Executor> executor);
    ~UiSession();
    UiSession(const UiSession &) = delete;
    UiSession &operator=(const UiSession &) = delete;
    std::future<void> Submit(Transaction transaction);
    std::future<void> Close();
  private:
    struct State;
    std::shared_ptr<Executor> executor_;
    std::shared_ptr<State> state_;
};
} // namespace meldra::execution
```
