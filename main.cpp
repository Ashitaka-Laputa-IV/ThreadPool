#include "ThreadPool.h"
#include <iostream>
#include <vector>
#include <chrono>

using namespace ThreadPool;
using namespace std;

// 简单的测试函数，无返回值
void testFunction(int id, int sleepTime) {
    cout << "Task " << id << " started, sleeping for " << sleepTime << "ms" << endl;
    this_thread::sleep_for(chrono::milliseconds(sleepTime));
    cout << "Task " << id << " completed" << endl;
}

// 带返回值的测试函数
int testFunctionWithReturn(int id, int value) {
    cout << "Task " << id << " started, value: " << value << endl;
    this_thread::sleep_for(chrono::milliseconds(100));
    int result = value * 2;
    cout << "Task " << id << " completed, result: " << result << endl;
    return result;
}

int main() {
    cout << "=== ThreadPool Test ===" << endl;
    
    // 创建线程池，使用4个线程
    ThreadPool pool(4);
    
    cout << "ThreadPool created with " << pool.size() << " threads" << endl;
    
    // 启动线程池
    pool.start();
    cout << "ThreadPool started" << endl;
    
    // 测试1：提交无返回值的任务
    cout << "\n--- Test 1: Submit tasks without return value ---" << endl;
    for (int i = 0; i < 5; ++i) {
        pool.submit(testFunction, i, (i + 1) * 100);
    }
    
    // 等待任务完成
    this_thread::sleep_for(chrono::seconds(1));
    
    // 测试2：提交带返回值的任务
    cout << "\n--- Test 2: Submit tasks with return value ---" << endl;
    vector<future<int>> results;
    for (int i = 0; i < 3; ++i) {
        results.emplace_back(
            pool.submit(testFunctionWithReturn, i, i + 10)
        );
    }
    
    // 获取并输出结果
    cout << "\n--- Getting results ---" << endl;
    for (size_t i = 0; i < results.size(); ++i) {
        cout << "Result " << i << ": " << results[i].get() << endl;
    }
    
    // 测试3：检查线程池状态
    cout << "\n--- Test 3: ThreadPool status ---" << endl;
    cout << "ThreadPool size: " << pool.size() << endl;
    cout << "Queue size: " << pool.queueSize() << endl;
    cout << "Is running: " << (pool.isRunning() ? "Yes" : "No") << endl;
    
    // 测试4：停止线程池
    cout << "\n--- Test 4: Stop ThreadPool ---" << endl;
    pool.stopThreadPool();
    cout << "ThreadPool stopped" << endl;
    cout << "Is running: " << (pool.isRunning() ? "Yes" : "No") << endl;
    
    // 测试5：尝试在停止后提交任务（应该抛出异常）
    cout << "\n--- Test 5: Submit after stop ---" << endl;
    try {
        pool.submit(testFunction, 999, 100);
        cout << "ERROR: Should have thrown exception!" << endl;
    } catch (const runtime_error& e) {
        cout << "Expected exception: " << e.what() << endl;
    }
    
    cout << "\n=== All tests completed ===" << endl;
    
    return 0;
}
