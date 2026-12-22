# UI execution integration

[中文](host-execution.md) | **English**

`MeldraUI.Execution` provides Executor, the host-thread HostQueue, and UiSession. The optional
`MeldraUI.Execution.SerialWorker` supplies a library-owned worker. Consumers may implement Executor.
Tasks run serially in posting order. TryPost must never run inline; rejection or throwing means not accepted.

Create sessions on the executor thread. Submit/Close futures report completed work or release; never
wait on queued work from that thread. Retain a session to retry rejected Close. Closing rejects new
transactions; closing a closed session succeeds.

The executor owns cleanup records without session self-references. After session destruction, accepted
transactions run first, then the next idle drain releases Runtime. Custom executors must call
DrainCleanups() with no queued/active work or frames, and DrainCleanups(true) before their thread exits
to close every dependent session. Cleanups return true when finished and must release on shutdown=true.
Completed records are removed at the next drain. ReportFailure receives rejected asynchronous close
and cleanup exceptions.

HostQueue::Close rejects new work; later Pump/Drain executes accepted tasks and closes sessions when idle.
Destruction on the creating thread closes and drains, including releasing the last queue owner inside
a task. Destroying a queue with pending work or cleanup records on another thread terminates the process.
Drain before the host UI thread exits. SerialWorker::Shutdown drains and joins off-worker, rejecting
self-wait on-worker. Destruction of its wrapper on-worker requests draining then exit. Cleanup and error
callbacks must not reenter draining.
