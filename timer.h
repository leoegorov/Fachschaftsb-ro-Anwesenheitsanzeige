#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

std::mutex mtx;  // Mutex for thread-safe output

bool timer_active = false;

void hourlyTimer(const std::function<void()>& func, int& secondsRemaining) {
    using namespace std::chrono;

    // secondsRemaining = 3600;  // 1 hour in seconds
    secondsRemaining = 10; // 10 seconds for testing

    // Set the timer to active
    timer_active = true;

    while (timer_active) {
        // Sleep for 1 second
        std::this_thread::sleep_for(seconds(1));

        // Update the time remaining
        secondsRemaining--;

        // Check if an hour has passed
        if (secondsRemaining <= 0) {
            // Reset the timer
            secondsRemaining = 3600;

            // Call the function
            func();
        }

        // Optional: Output the time remaining (thread-safe)
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::cout << "Time remaining: " << secondsRemaining << " seconds" << std::endl;
        }
    }
}

// Callback function:
void timer_end() {
    std::lock_guard<std::mutex> lock(mtx);
    if (timer_active) {
        std::cout << "Active countdown stopped" << std::endl;
    }
    timer_active = false;
}

