#include <iostream>
#include <thread>
#include <chrono>
#include <stdexcept>

using namespace std::chrono_literals;

//==============================================================================
// EXAMPLE 1: Basic Thread Lifecycle Management
//==============================================================================

void example1_std_thread() {
    std::cout << "=== std::thread: Manual Lifetime Management ===\n";

    std::thread worker([]() {
        std::cout << "  [Worker] Starting task\n";
        std::this_thread::sleep_for(200ms);
        std::cout << "  [Worker] Task completed\n";
    });

    // CRITICAL: Must explicitly join or detach!
    // Forgetting this causes std::terminate() to be called
    worker.join();

    std::cout << "  [Main] Worker joined successfully\n\n";
}

void example1_jthread() {
    std::cout << "=== std::jthread: Automatic Lifetime Management ===\n";

    std::jthread worker([]() {
        std::cout << "  [Worker] Starting task\n";
        std::this_thread::sleep_for(200ms);
        std::cout << "  [Worker] Task completed\n";
    });

    // No explicit join() needed - happens automatically at scope exit
    std::cout << "  [Main] Exiting scope (auto-join happens here)\n\n";
}

//==============================================================================
// EXAMPLE 2: Exception Safety
//==============================================================================

void example2_std_thread_unsafe() {
    std::cout << "=== std::thread: Exception Hazard ===\n";

    try {
        std::thread worker([]() {
            std::this_thread::sleep_for(100ms);
        });

        // If exception occurs here, worker.join() is never called
        // This causes std::terminate()!
        // throw std::runtime_error("Oops!");  // Uncomment to see crash

        worker.join();
        std::cout << "  [Main] No exception - safe\n\n";
    } catch (...) {
        std::cout << "  [Main] Caught exception (but thread leaked!)\n\n";
    }
}

void example2_jthread_safe() {
    std::cout << "=== std::jthread: Exception Safe ===\n";

    try {
        std::jthread worker([]() {
            std::this_thread::sleep_for(100ms);
        });

        // Even if exception occurs, jthread destructor ensures proper cleanup
        throw std::runtime_error("Exception thrown!");

    } catch (const std::exception& e) {
        std::cout << "  [Main] Caught: " << e.what() << "\n";
        std::cout << "  [Main] Thread was automatically joined\n\n";
    }
}

//==============================================================================
// EXAMPLE 3: Cooperative Cancellation with stop_token
//==============================================================================

void example3_std_thread_cancellation() {
    std::cout << "=== std::thread: Manual Cancellation (Complex) ===\n";

    // Need external synchronization mechanism
    std::atomic<bool> stop_flag{false};

    std::thread worker([&stop_flag]() {
        int iterations = 0;
        while (!stop_flag && iterations < 10) {
            std::cout << "  [Worker] Iteration " << iterations << "\n";
            std::this_thread::sleep_for(50ms);
            iterations++;
        }
        std::cout << "  [Worker] Stopped at iteration " << iterations << "\n";
    });

    std::this_thread::sleep_for(150ms);
    stop_flag = true;  // Signal to stop
    worker.join();

    std::cout << "  [Main] Worker stopped\n\n";
}

void example3_jthread_cancellation() {
    std::cout << "=== std::jthread: Built-in Cancellation (Simple) ===\n";

    std::jthread worker([](std::stop_token stoken) {
        int iterations = 0;
        while (!stoken.stop_requested() && iterations < 10) {
            std::cout << "  [Worker] Iteration " << iterations << "\n";
            std::this_thread::sleep_for(50ms);
            iterations++;
        }
        std::cout << "  [Worker] Stopped at iteration " << iterations << "\n";
    });

    std::this_thread::sleep_for(150ms);
    worker.request_stop();  // Cooperative stop request

    // Auto-joins when worker goes out of scope
    std::cout << "  [Main] Stop requested\n\n";
}

//==============================================================================
// EXAMPLE 4: Real-World Use Case - Background Task Processing
//==============================================================================

class TaskProcessor_Old {
    std::thread worker_thread;
    std::atomic<bool> should_stop{false};

public:
    TaskProcessor_Old() : worker_thread([this]() {
        while (!should_stop) {
            std::this_thread::sleep_for(100ms);
            // Process tasks...
        }
    }) {}

    ~TaskProcessor_Old() {
        should_stop = true;
        if (worker_thread.joinable()) {
            worker_thread.join();  // Must remember this!
        }
    }
};

class TaskProcessor_New {
    std::jthread worker_thread;

public:
    TaskProcessor_New() : worker_thread([](std::stop_token stoken) {
        while (!stoken.stop_requested()) {
            std::this_thread::sleep_for(100ms);
            // Process tasks...
        }
    }) {}

    // Destructor is trivial - automatic cleanup!
    ~TaskProcessor_New() = default;
};

void example4_real_world() {
    std::cout << "=== Real-World Example: Background Task Processor ===\n";

    {
        TaskProcessor_Old processor;
        std::cout << "  [Old] Processor created (complex destructor needed)\n";
        std::this_thread::sleep_for(250ms);
    }
    std::cout << "  [Old] Processor destroyed\n\n";

    {
        TaskProcessor_New processor;
        std::cout << "  [New] Processor created (trivial destructor)\n";
        std::this_thread::sleep_for(250ms);
    }
    std::cout << "  [New] Processor destroyed (auto cleanup)\n\n";
}

//==============================================================================
// Main Demonstration
//==============================================================================

int main() {
    std::cout << "\n=== std::jthread Benefits Demonstration (C++20) ===\n\n";

    // 1. Automatic joining
    example1_std_thread();
    example1_jthread();

    // 2. Exception safety
    example2_std_thread_unsafe();
    example2_jthread_safe();

    // 3. Cooperative cancellation
    example3_std_thread_cancellation();
    example3_jthread_cancellation();

    // 4. Real-world pattern
    example4_real_world();

    std::cout << "\n=== Key Takeaways ===\n";
    std::cout << "  - std::jthread auto-joins (no manual cleanup)\n";
    std::cout << "  - Exception-safe by design\n";
    std::cout << "  - Built-in cooperative cancellation\n";
    std::cout << "  - Simpler, safer code\n";

    return 0;
}
