# UI 执行接入

**中文** | [English](host-execution.en.md)

`MeldraUI.Execution` 提供 Executor、宿主线程 HostQueue 和 UiSession；可选的
`MeldraUI.Execution.SerialWorker` 提供库自建工作线程。消费方可实现 Executor。
任务按提交顺序串行执行，TryPost 不得内联执行任务；拒绝或抛出表示未接收。

在执行器线程创建会话。Submit/Close 的 future 表示事务或释放已完成，不得在执行器线程
等待尚未执行的任务。关闭被拒绝时可保留会话重试 Close；关闭期间拒绝新事务，终态关闭成功。

执行器持有清理记录，无会话自引用。会话析构后，已接收事务先执行，下一个空闲排空点释放 Runtime。
自定义执行器须在没有排队或活动事务、没有活动帧时调用 DrainCleanups()，在线程停止前调用
DrainCleanups(true) 关闭全部依赖会话。清理返回 true 表示完成，shutdown=true 时必须释放。
已关闭记录在下一次排空时移除。异步关闭拒绝和清理异常通过 ReportFailure 报告。

HostQueue::Close 拒绝新任务；后续 Pump/Drain 执行已接收任务，空闲后关闭会话。
队列在创建线程析构时自动关闭并排空，包括任务内释放最后一个队列所有者。
含待执行任务或清理记录的队列不得在其他线程销毁；违例会终止程序。退出宿主 UI 线程前必须排空。
SerialWorker::Shutdown 在工作线程外排空并加入线程，在工作线程内拒绝自等待；工作线程内
析构包装对象会请求排空并退出。清理和异常回调不得重新进入排空。
