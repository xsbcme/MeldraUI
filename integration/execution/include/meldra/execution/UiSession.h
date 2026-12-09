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
