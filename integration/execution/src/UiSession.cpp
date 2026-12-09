#include <meldra/execution/UiSession.h>
#include <mutex>
#include <stdexcept>
#include <utility>
namespace meldra::execution
{
struct UiSession::State
{
    std::unique_ptr<Runtime> runtime;
    std::mutex mutex;
    bool closing = false;
    bool closed = false;
    bool abandoned = false;

    void FinishClose()
    {
        runtime.reset();
        std::lock_guard lock(mutex);
        closed = true;
        closing = false;
    }
};
namespace
{
std::future<void> Failed(const char *message)
{
    std::promise<void> promise;
    promise.set_exception(std::make_exception_ptr(std::runtime_error(message)));
    return promise.get_future();
}
} // namespace
UiSession::UiSession(std::shared_ptr<Executor> executor) : state_(std::make_shared<State>())
{
    if (!executor || !executor->IsCurrentThread())
        throw std::invalid_argument("UiSession must be created on its executor thread");
    executor_ = std::move(executor);
    state_->runtime = std::make_unique<Runtime>();
    executor_->RegisterCleanup([state = state_](bool shutdown) {
        {
            std::lock_guard lock(state->mutex);
            if (state->closed)
                return true;
            if (!shutdown && !state->abandoned)
                return false;
        }
        state->FinishClose();
        return true;
    });
}
UiSession::~UiSession()
{
    if (!state_)
        return;
    {
        std::lock_guard lock(state_->mutex);
        state_->abandoned = true;
        if (state_->closing || state_->closed)
            return;
    }
    try
    {
        auto result = Close();
        if (result.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            result.get();
    }
    catch (...)
    {
        executor_->ReportFailure(std::current_exception());
    }
}
std::future<void> UiSession::Submit(Transaction transaction)
{
    if (!transaction)
        return Failed("Empty UI transaction");
    auto state = state_;
    auto completion = std::make_shared<std::promise<void>>();
    auto future = completion->get_future();
    std::lock_guard lock(state->mutex);
    if (state->closing || state->closed)
        return Failed("UI session is closing");
    try
    {
        if (!executor_->TryPost([state, completion, transaction = std::move(transaction)] {
                try
                {
                    transaction(*state->runtime);
                    completion->set_value();
                }
                catch (...)
                {
                    completion->set_exception(std::current_exception());
                }
            }))
            return Failed("UI executor rejected transaction");
    }
    catch (...)
    {
        completion->set_exception(std::current_exception());
    }
    return future;
}
std::future<void> UiSession::Close()
{
    auto state = state_;
    auto completion = std::make_shared<std::promise<void>>();
    auto future = completion->get_future();
    std::lock_guard lock(state->mutex);
    if (state->closed)
    {
        completion->set_value();
        return future;
    }
    if (state->closing)
        return Failed("UI session close is already in progress");
    state->closing = true;
    try
    {
        if (!executor_->TryPost([state, completion] {
                state->FinishClose();
                completion->set_value();
            }))
        {
            state->closing = false;
            return Failed("UI executor rejected close; retry while executor is running");
        }
    }
    catch (...)
    {
        state->closing = false;
        completion->set_exception(std::current_exception());
    }
    return future;
}
} // namespace meldra::execution
