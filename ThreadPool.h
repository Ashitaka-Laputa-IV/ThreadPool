#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>

namespace ThreadPool {

class ThreadPool {
private:
    // 工作线程列表
    std::vector<std::thread> workers;
    // 任务队列
    std::queue<std::function<void()>> tasks;
    
    // 同步机制
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
    
    // 线程池是否已启动
    bool started;

public:
    // 构造函数，默认线程数为CPU核心数
    explicit ThreadPool(size_t threads = std::thread::hardware_concurrency());
    
    // 析构函数
    ~ThreadPool();
    
    // 启动线程池
    void start();
    
    // 停止线程池
    void stopThreadPool();
    
    // 提交任务到线程池，返回future以便获取结果
    template<class F, class... Args>
    auto submit(F&& f, Args&&... args) 
        -> std::future<typename std::result_of<F(Args...)>::type>;
    
    // 获取线程池大小
    size_t size() const;
    
    // 获取当前任务队列大小
    size_t queueSize() const;
    
    // 检查线程池是否正在运行
    bool isRunning() const;
};

// 模板方法的实现需要包含在头文件中，或者通过tcc文件包含
#include "ThreadPool.tcc"

} // namespace ThreadPool

#endif // THREAD_POOL_H
