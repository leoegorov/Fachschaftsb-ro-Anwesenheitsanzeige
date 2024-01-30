#pragma once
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
std::mutex circleMutex;  // Mutex for thread-safe output

bool timer_active = false;
static int hour_counter = 0;
static int seconds_remaining = 0;
static const char* phrase_is_present = "unbesetzt";

void timer_start() {
    using namespace std::chrono;

    // Set the timer to active
    timer_active = true;
    // Set phrased status
    // std::lock_guard<std::mutex> lock(circleMutex);
    // circle_current = circle_g;
    phrase_is_present = "besetzt";

    while (timer_active) {
        // Sleep for 1 second
        std::this_thread::sleep_for(seconds(1));

        // Update the time remaining
        seconds_remaining--;

        // Output the time remaining
        // std::cout << "Time remaining: " << seconds_remaining << " seconds" << std::endl;

        // Update the hour counter
        // set hour_counter to full int devision of seconds_remaining / 3600
        hour_counter = seconds_remaining / 3600;
        // std::cout << "Hour counter now at " << hour_counter << std::endl;

        // Check if countdown has finished
        if (seconds_remaining <= 0) {
            // Stop the timer
            timer_active = false;
            // Set the phrased status
            phrase_is_present = "unbesetzt";
            // std::lock_guard<std::mutex> lock(circleMutex);
            // circle_current = circle_o;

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
    // std::cout << "doing funny things" << std::endl;

    // Set the thread completed flag
    is_thread_completed = true;
    
}

