#ifndef THREAD_POOL_TCC
#define THREAD_POOL_TCC

namespace ThreadPool {

// 构造函数实现
ThreadPool::ThreadPool(size_t threads) 
    : stop(false), started(false)
{
    // 如果线程数为0，使用默认值
    if (threads == 0) {
        threads = std::thread::hardware_concurrency();
        // 确保至少有一个线程
        if (threads == 0) {
            threads = 1;
        }
    }
    
    // 预分配工作线程内存
    workers.reserve(threads);
}

// 析构函数实现
ThreadPool::~ThreadPool()
{
    stopThreadPool();
}

// 启动线程池
void ThreadPool::start()
{
    if (started) {
        return; // 已经启动，直接返回
    }
    
    { // 加锁区域，创建工作线程
        std::unique_lock<std::mutex> lock(queue_mutex);
        started = true;
        stop = false;
        
        // 创建工作线程
        for (size_t i = 0; i < workers.capacity(); ++i) {
            workers.emplace_back(
                [this] {
                    for (;;) {
                        std::function<void()> task;
                        
                        { // 加锁区域，从队列获取任务
                            std::unique_lock<std::mutex> lock(this->queue_mutex);
                            
                            // 等待条件：队列不为空 或者 线程池停止
                            this->condition.wait(lock, 
                                [this] { return this->stop || !this->tasks.empty(); });
                            
                            // 如果线程池停止且队列为空，退出线程
                            if (this->stop && this->tasks.empty()) {
                                return;
                            }
                            
                            // 从队列获取一个任务
                            task = std::move(this->tasks.front());
                            this->tasks.pop();
                        }
                        
                        // 执行任务
                        task();
                    }
                }
            );
        }
    }
}

// 停止线程池
void ThreadPool::stopThreadPool()
{
    if (!started) {
        return; // 未启动，直接返回
    }
    
    { // 加锁区域，设置停止标志
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
        started = false;
    }
    
    // 唤醒所有等待的线程
    condition.notify_all();
    
    // 等待所有线程完成
    for (std::thread &worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    
    // 清空工作线程列表
    workers.clear();
    
    // 清空任务队列
    std::queue<std::function<void()>> empty_queue;
    std::swap(tasks, empty_queue);
}

// 提交任务到线程池
template<class F, class... Args>
auto ThreadPool::submit(F&& f, Args&&... args) 
    -> std::future<typename std::result_of<F(Args...)>::type>
{
    using return_type = typename std::result_of<F(Args...)>::type;
    
    // 创建一个共享指针包装的任务
    auto task = std::make_shared< std::packaged_task<return_type()> >(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    
    std::future<return_type> res = task->get_future();
    
    { // 加锁区域，将任务添加到队列
        std::unique_lock<std::mutex> lock(queue_mutex);
        
        // 如果线程池已停止，不能添加新任务
        if (stop) {
            throw std::runtime_error("submit on stopped ThreadPool");
        }
        
        // 将任务添加到队列
        tasks.emplace([task]() { (*task)(); });
    }
    
    // 唤醒一个等待的线程
    condition.notify_one();
    
    return res;
}

// 获取线程池大小
size_t ThreadPool::size() const
{
    return workers.size();
}

// 获取当前任务队列大小
size_t ThreadPool::queueSize() const
{
    std::unique_lock<std::mutex> lock(queue_mutex);
    return tasks.size();
}

// 检查线程池是否正在运行
bool ThreadPool::isRunning() const
{
    return started && !stop;
}

} // namespace ThreadPool

#endif // THREAD_POOL_TCC
