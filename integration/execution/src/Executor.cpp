#include <meldra/execution/Executor.h>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <vector>

namespace meldra::execution
{
struct Executor::CleanupState
{
    std::mutex mutex;
    std::vector<Cleanup> entries;
    bool stopped = false;
    bool draining = false;

    std::size_t Drain(bool shutdown)
    {
        std::vector<Cleanup> batch;
        {
            std::lock_guard lock(mutex);
            if (draining)
                throw std::logic_error("Executor cleanup cannot reenter");
            if (shutdown)
                stopped = true;
            draining = true;
            batch.swap(entries);
        }
        std::size_t released = 0;
        std::exception_ptr failure;
        for (auto &cleanup : batch)
        {
            try
            {
                if (cleanup(shutdown))
                {
                    cleanup = {};
                    ++released;
                }
            }
            catch (...)
            {
                if (!failure)
                    failure = std::current_exception();
            }
        }
        {
            std::lock_guard lock(mutex);
            for (auto &cleanup : batch)
                if (cleanup)
                    entries.push_back(std::move(cleanup));
            draining = false;
        }
        if (failure)
            std::rethrow_exception(failure);
        return released;
    }
};

Executor::Executor() : cleanups_(std::make_shared<CleanupState>())
{
}
Executor::~Executor() = default;
void Executor::RegisterCleanup(Cleanup cleanup)
{
    if (!IsCurrentThread() || !cleanup)
        throw std::logic_error("Register cleanup on the executor thread with a valid callback");
    std::lock_guard lock(cleanups_->mutex);
    if (cleanups_->stopped)
        throw std::logic_error("Executor cleanup has stopped");
    cleanups_->entries.push_back(std::move(cleanup));
}
std::size_t Executor::DrainCleanups(bool shutdown)
{
    if (!IsCurrentThread())
        throw std::logic_error("Drain cleanup on the executor thread");
    return cleanups_->Drain(shutdown);
}
std::size_t Executor::PendingCleanups() const
{
    std::lock_guard lock(cleanups_->mutex);
    return cleanups_->entries.size();
}
std::function<std::size_t(bool)> Executor::CleanupDrainer() const
{
    return [state = cleanups_](bool shutdown) { return state->Drain(shutdown); };
}
} // namespace meldra::execution
