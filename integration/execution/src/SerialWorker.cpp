#include <condition_variable>
#include <deque>
#include <meldra/execution/SerialWorker.h>
#include <mutex>
#include <stdexcept>
#include <thread>
namespace meldra::execution
{
struct SerialWorker::Impl
{
    std::mutex mutex;
    std::mutex joinMutex;
    std::condition_variable changed;
    std::deque<Task> tasks;
    ErrorHandler errors;
    std::thread worker;
    std::thread::id owner;
    bool stopping = false;
    bool started = false;
};
SerialWorker::SerialWorker(ErrorHandler errors) : impl_(std::make_shared<Impl>())
{
    impl_->errors = std::move(errors);
    auto state = impl_;
    state->worker = std::thread([state, drain = CleanupDrainer()] {
        {
            std::lock_guard lock(state->mutex);
            state->owner = std::this_thread::get_id();
            state->started = true;
        }
        state->changed.notify_all();
        for (;;)
        {
            Task task;
            {
                std::unique_lock lock(state->mutex);
                state->changed.wait(lock, [state] { return state->stopping || !state->tasks.empty(); });
                if (state->tasks.empty())
                {
                    lock.unlock();
                    try
                    {
                        drain(true);
                    }
                    catch (...)
                    {
                        try
                        {
                            if (state->errors)
                                state->errors(std::current_exception());
                        }
                        catch (...)
                        {
                        }
                    }
                    return;
                }
                task = std::move(state->tasks.front());
                state->tasks.pop_front();
            }
            try
            {
                task();
            }
            catch (...)
            {
                try
                {
                    if (state->errors)
                        state->errors(std::current_exception());
                }
                catch (...)
                {
                }
            }
            bool idle;
            {
                std::lock_guard lock(state->mutex);
                idle = state->tasks.empty();
            }
            if (idle)
            {
                try
                {
                    drain(false);
                }
                catch (...)
                {
                    try
                    {
                        if (state->errors)
                            state->errors(std::current_exception());
                    }
                    catch (...)
                    {
                    }
                }
            }
        }
    });
    std::unique_lock lock(state->mutex);
    state->changed.wait(lock, [state] { return state->started; });
}
SerialWorker::~SerialWorker()
{
    if (!IsCurrentThread())
    {
        Shutdown();
        return;
    }
    {
        std::lock_guard lock(impl_->mutex);
        impl_->stopping = true;
    }
    impl_->changed.notify_all();
    if (impl_->worker.joinable())
        impl_->worker.detach();
}
bool SerialWorker::IsCurrentThread() const noexcept
{
    return impl_->owner == std::this_thread::get_id();
}
bool SerialWorker::TryPost(Task task)
{
    if (!task)
        return false;
    {
        std::lock_guard lock(impl_->mutex);
        if (impl_->stopping)
            return false;
        impl_->tasks.push_back(std::move(task));
    }
    impl_->changed.notify_one();
    return true;
}
void SerialWorker::ReportFailure(std::exception_ptr failure) noexcept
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
void SerialWorker::Shutdown()
{
    if (IsCurrentThread())
        throw std::logic_error("SerialWorker cannot join itself");
    std::lock_guard joinLock(impl_->joinMutex);
    {
        std::lock_guard lock(impl_->mutex);
        impl_->stopping = true;
    }
    impl_->changed.notify_all();
    if (impl_->worker.joinable())
        impl_->worker.join();
}
} // namespace meldra::execution
