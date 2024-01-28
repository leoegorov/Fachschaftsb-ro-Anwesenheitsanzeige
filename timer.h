#include <chrono>
#include <functional>
#include <iostream>
#include <atomic>
#include <mutex>
#include <thread>

void timer_start();
void timer_end();

std::atomic<bool> is_thread_completed(true);
std::mutex mtx;  // Mutex for thread-safe output

bool timer_active = false;
static int hour_counter = 0;
int seconds_remaining = 0;

void timer_start() {
    using namespace std::chrono;

    // Set the timer to active
    timer_active = true;

    while (timer_active) {
        // Sleep for 1 second
        std::this_thread::sleep_for(seconds(1));

        // Update the time remaining
        seconds_remaining--;

        // Update the hour counter
        if (seconds_remaining % 3600 == 1800) {
            hour_counter--;
            std::cout << "Hour counter reduced by one, now at " << hour_counter << std::endl;
        }

        // Output the time remaining (thread-safe)
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << "Time remaining: " << seconds_remaining << " seconds" << std::endl;

        // Check if countdown has finished
        if (seconds_remaining <= 0) {
            // Stop the timer
            timer_active = false;

            // std::lock_guard<std::mutex> lock(mtx);
            std::cout << "Countdown stopped" << std::endl;

            // reset the hour counter
            hour_counter = 0;
            // reset the seconds remaining
            seconds_remaining = 0;

            // Call the function
            timer_end();
        }
    }
}

// Callback function:
void timer_end() {
    // do something
    // std::lock_guard<std::mutex> lock(mtx);  // Don't need, non blocking write
    std::cout << "doing funny things" << std::endl;

    // Set the thread completed flag
    is_thread_completed = true;
    
}

