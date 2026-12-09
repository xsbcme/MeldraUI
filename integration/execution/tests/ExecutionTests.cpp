#include <atomic>
#include <iostream>
#include <meldra/execution/HostQueue.h>
#include <meldra/execution/SerialWorker.h>
#include <meldra/execution/UiSession.h>
#include <stdexcept>
#include <thread>
using namespace meldra::execution;
class RejectingExecutor final : public Executor
{
  public:
    HostQueue queue;
    bool reject = true;
    bool throwOnPost = false;
    int failures = 0;
    ~RejectingExecutor() override
    {
        queue.Drain();
        DrainCleanups(true);
    }
    bool IsCurrentThread() const noexcept override
    {
        return queue.IsCurrentThread();
    }
    bool TryPost(Task task) override
    {
        if (throwOnPost)
            throw std::runtime_error("Post failed");
        return !reject && queue.TryPost(std::move(task));
    }
    void ReportFailure(std::exception_ptr error) noexcept override
    {
        ++failures;
        queue.ReportFailure(error);
    }
};
void Require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
std::weak_ptr<int> ObserveRuntime(UiSession &session, HostQueue &queue)
{
    auto resource = std::make_shared<int>(0);
    std::weak_ptr<int> weak = resource;
    auto installed = session.Submit([resource](meldra::Runtime &runtime) {
        runtime.SetPlatformServices({[resource] { return std::string{}; }, {}});
    });
    queue.Drain();
    installed.get();
    return weak;
}
void CleanupTests()
{
    HostQueue reentrant;
    bool rejectedPump = false;
    reentrant.TryPost([&] {
        try { reentrant.Drain(); }
        catch (const std::logic_error &) { rejectedPump = true; }
        reentrant.Close();
    });
    reentrant.Drain();
    Require(rejectedPump, "Host queue allowed reentrant draining");
    for (bool throws : {false, true})
    {
        auto executor = std::make_shared<RejectingExecutor>();
        executor->reject = false;
        auto session = std::make_unique<UiSession>(executor);
        auto resource = ObserveRuntime(*session, executor->queue);
        executor->reject = true;
        executor->throwOnPost = throws;
        auto rejected = session->Close();
        bool failed = false;
        try
        {
            rejected.get();
        }
        catch (...)
        {
            failed = true;
        }
        Require(failed, "Close rejection did not reach caller");
        std::thread([session = std::move(session)] {}).join();
        Require(executor->failures == 1, "Abandoned close did not report failure");
        Require(!resource.expired(), "Runtime was destroyed off the executor thread");
        Require(executor->DrainCleanups() == 1, "Executor could not recover an abandoned session");
        Require(resource.expired() && executor->PendingCleanups() == 0, "Cleanup remained retained");
    }
    auto queue = std::make_shared<HostQueue>();
    auto session = std::make_unique<UiSession>(queue);
    auto resource = ObserveRuntime(*session, *queue);
    int executed = 0;
    auto transaction = session->Submit([&](auto &) { ++executed; });
    queue->Close();
    std::thread([session = std::move(session)] {}).join();
    queue->Drain();
    transaction.get();
    Require(executed == 1 && resource.expired(), "Closed queue lost accepted work or cleanup");

    // Closing the executor also closes live sessions, before the owner thread goes away.
    auto liveQueue = std::make_shared<HostQueue>();
    UiSession live(liveQueue);
    auto liveResource = ObserveRuntime(live, *liveQueue);
    liveQueue->Close();
    liveQueue->Drain();
    Require(liveResource.expired(), "Queue shutdown left a live Runtime");
    live.Close().get();
    bool refused = false;
    try
    {
        live.Submit([](auto &) {}).get();
    }
    catch (...)
    {
        refused = true;
    }
    Require(refused, "Stopped session accepted work");

    // Destroying a queue drains accepted work, including destruction from its own task.
    auto destroyQueue = std::make_shared<HostQueue>();
    bool ran = false;
    destroyQueue->TryPost([&] { destroyQueue.reset(); });
    destroyQueue->TryPost([&] { ran = true; });
    destroyQueue->Pump(1);
    Require(!destroyQueue && ran, "Queue destruction inside a task lost accepted work");

    std::weak_ptr<int> destructorResource;
    bool destructorRan = false;
    {
        auto destructorQueue = std::make_shared<HostQueue>();
        auto abandoned = std::make_unique<UiSession>(destructorQueue);
        destructorResource = ObserveRuntime(*abandoned, *destructorQueue);
        destructorQueue->TryPost([&] { destructorRan = true; });
        abandoned.reset();
    }
    Require(destructorRan && destructorResource.expired(), "Queue destruction did not drain cleanup");

    auto concurrentQueue = std::make_shared<HostQueue>();
    UiSession concurrent(concurrentQueue);
    std::future<void> first, second;
    std::thread one([&] { first = concurrent.Close(); });
    std::thread two([&] { second = concurrent.Close(); });
    one.join();
    two.join();
    Require(concurrentQueue->Drain() == 1, "Concurrent close scheduled multiple owners");
    int succeeded = 0;
    for (auto *result : {&first, &second})
        try
        {
            result->get();
            ++succeeded;
        }
        catch (...)
        {
        }
    Require(succeeded == 1, "Concurrent close did not have one cleanup owner");
    concurrent.Close().get();

    auto worker = std::make_shared<SerialWorker>();
    std::promise<bool> selfShutdown;
    worker->TryPost([&] {
        try { worker->Shutdown(); selfShutdown.set_value(false); }
        catch (const std::logic_error &) { selfShutdown.set_value(true); }
    });
    Require(selfShutdown.get_future().get(), "Worker allowed self-joining shutdown");
    std::promise<std::unique_ptr<UiSession>> created;
    worker->TryPost([&] { created.set_value(std::make_unique<UiSession>(worker)); });
    auto workerSession = created.get_future().get();
    auto workerResource = std::make_shared<int>(0);
    std::weak_ptr<int> weakWorker = workerResource;
    workerSession
        ->Submit([resource = workerResource](auto &runtime) {
            runtime.SetPlatformServices({[resource] { return std::string{}; }, {}});
        })
        .get();
    workerResource.reset();
    worker->Shutdown();
    Require(weakWorker.expired() && worker->PendingCleanups() == 0,
            "Worker shutdown left live Runtime resources");
    workerSession->Close().get();
    workerSession.reset();
}
int main()
{
    try
    {
        CleanupTests();
        auto queue = std::make_shared<HostQueue>();
        UiSession session(queue);
        int value = 0;
        auto first =
            session.Submit([&](meldra::Runtime &runtime) { value = runtime.Identity() != 0 ? 1 : -1; });
        auto second = session.Submit([&](meldra::Runtime &) { value *= 2; });
        auto closed = session.Close();
        auto refused = session.Submit([](auto &) {});
        if (queue->Drain() != 3)
            throw std::runtime_error("Incorrect queued task count");
        first.get();
        second.get();
        closed.get();
        if (value != 2)
            throw std::runtime_error("Incorrect execution order");
        try
        {
            refused.get();
            throw std::runtime_error("Transaction was accepted during close");
        }
        catch (const std::runtime_error &e)
        {
            if (std::string(e.what()) == "Transaction was accepted during close")
                throw;
        }
        session.Close().get();
        auto rejecting = std::make_shared<RejectingExecutor>();
        UiSession retrySession(rejecting);
        auto rejectedClose = retrySession.Close();
        bool closeFailed = false;
        try
        {
            rejectedClose.get();
        }
        catch (const std::runtime_error &)
        {
            closeFailed = true;
        }
        if (!closeFailed)
            throw std::runtime_error("Rejected close did not report failure");
        rejecting->reject = false;
        auto retriedClose = retrySession.Close();
        if (rejecting->queue.Drain() != 1)
            throw std::runtime_error("Retried close was not queued");
        retriedClose.get();
        retrySession.Close().get();
        auto worker = std::make_shared<SerialWorker>();
        std::promise<void> done;
        auto future = done.get_future();
        if (!worker->TryPost([worker, &done] {
                try
                {
                    UiSession workSession(worker);
                    auto operation =
                        workSession.Submit([](meldra::Runtime &runtime) { (void)runtime.Identity(); });
                    auto close = workSession.Close();
                    // A separate continuation observes both completions off-worker.
                    std::thread([op = std::move(operation), finish = std::move(close), &done]() mutable {
                        try
                        {
                            op.get();
                            finish.get();
                            done.set_value();
                        }
                        catch (...)
                        {
                            done.set_exception(std::current_exception());
                        }
                    }).detach();
                }
                catch (...)
                {
                    done.set_exception(std::current_exception());
                }
            }))
            throw std::runtime_error("Worker rejected task");
        future.get();
        worker->Shutdown();
        if (worker->TryPost([] {}))
            throw std::runtime_error("Worker accepted after shutdown");
        std::cout << "Execution contracts passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
