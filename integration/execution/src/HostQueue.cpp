#include <deque>
#include <meldra/execution/HostQueue.h>
#include <mutex>
#include <stdexcept>
#include <thread>
namespace meldra::execution
{
struct HostQueue::Impl
{
    std::thread::id owner = std::this_thread::get_id();
    std::mutex mutex;
    std::deque<Task> tasks;
    ErrorHandler errors;
    bool closed = false;
    bool pumping = false;
    bool destroyed = false;
};
HostQueue::HostQueue(ErrorHandler errors) : impl_(std::make_shared<Impl>())
{
    impl_->errors = std::move(errors);
}
HostQueue::~HostQueue()
{
    // Like a host-owned window, a queue with UI resources must be destroyed on its owner.
    if (!IsCurrentThread())
    {
        std::lock_guard lock(impl_->mutex);
        if (!impl_->tasks.empty() || PendingCleanups())
            std::terminate();
        return;
    }
    Close();
    impl_->destroyed = true;
    if (impl_->pumping)
        return; // The active pump owns the queue storage and finishes draining.
    try
    {
        Drain();
    }
    catch (...)
    {
        ReportFailure(std::current_exception());
    }
}
bool HostQueue::IsCurrentThread() const noexcept
{
    return impl_->owner == std::this_thread::get_id();
}
bool HostQueue::TryPost(Task task)
{
    if (!task)
        return false;
    std::lock_guard lock(impl_->mutex);
    if (impl_->closed)
        return false;
    impl_->tasks.push_back(std::move(task));
    return true;
}
void HostQueue::ReportFailure(std::exception_ptr failure) noexcept
{
    try
    {
        if (impl_->errors)
            impl_->errors(failure);
    }
    catch (...)
    {
    }
}
std::size_t HostQueue::Pump(std::size_t maximum)
{
    auto state = impl_;
    auto drain = CleanupDrainer();
    if (!IsCurrentThread() || state->pumping)
        throw std::logic_error("HostQueue pump requires its owner thread and cannot reenter");
    struct Guard
    {
        bool &flag;
        ~Guard()
        {
            flag = false;
        }
    } guard{state->pumping};
    state->pumping = true;
    auto report = [&state](std::exception_ptr failure) {
        try
        {
            if (state->errors)
                state->errors(failure);
        }
        catch (...)
        {
        }
    };
    std::size_t count = 0;
    while (count < maximum || state->destroyed)
    {
        Task task;
        {
            std::lock_guard lock(state->mutex);
            if (state->tasks.empty())
                break;
            task = std::move(state->tasks.front());
            state->tasks.pop_front();
        }
        try
        {
            task();
        }
        catch (...)
        {
            report(std::current_exception());
        }
        ++count;
    }
    bool idle, closed;
    {
        std::lock_guard lock(state->mutex);
        idle = state->tasks.empty();
        closed = state->closed;
    }
    if (idle)
    {
        try
        {
            drain(closed);
        }
        catch (...)
        {
            report(std::current_exception());
        }
    }
    return count;
}
std::size_t HostQueue::Drain()
{
    return Pump(static_cast<std::size_t>(-1));
}
void HostQueue::Close()
{
    std::lock_guard lock(impl_->mutex);
    impl_->closed = true;
}
} // namespace meldra::execution
