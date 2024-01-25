#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

std::mutex mtx;  // Mutex for thread-safe output

bool timer_active = false;

void hourlyTimer(const std::function<void()>& func, int& secondsRemaining) {
    using namespace std::chrono;

    // Set the timer to active
    timer_active = true;

    while (timer_active) {
        // Sleep for 1 second
        std::this_thread::sleep_for(seconds(1));

        // Update the time remaining
        secondsRemaining--;

        // Output the time remaining (thread-safe)
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << "Time remaining: " << secondsRemaining << " seconds" << std::endl;

        // Check if countdown has finished
        if (secondsRemaining <= 0) {
            // Stop the timer
            timer_active = false;

            // std::lock_guard<std::mutex> lock(mtx);
            std::cout << "Countdown stopped" << std::endl;

            // Call the function
            func();
        }
    }
}

// Callback function:
void timer_end() {
    // do something
    std::lock_guard<std::mutex> lock(mtx);
    std::cout << "doing funny things" << std::endl;
}

