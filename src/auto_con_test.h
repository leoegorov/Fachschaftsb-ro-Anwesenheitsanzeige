#pragma once
#include <chrono>
#include <functional>
#include <iostream>
#include <atomic>
#include <mutex>
#include <thread>

int http_response_code_telegram = 0;
int http_response_code_fs = 0;
int http_response_code_isar = 0;
bool online = true;

void test_connection(const char* url, int* response_code) {
    CURL* curl = curl_easy_init();
    if (curl) {
        CURLcode res;

        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
        res = curl_easy_perform(curl);

        if (res == CURLE_OK) {
            long temp_response_code;
            // std::cout << url << " : " << temp_response_code << std::endl;  // debug
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &temp_response_code);
            *response_code = static_cast<int>(temp_response_code);
        }

        curl_easy_cleanup(curl);
    }
}

void auto_test_connections() {
    // fs.lmu.de
    int response_code = 0;
    test_connection("https://fs.lmu.de/", &response_code);
    std::cout << "Auto fs.lmu.de connection test response code: " << response_code << std::endl;
    // if (response_code >= 200 && response_code < 400) {
    //     http_response_code_fs = true; 
    // }
    // else {
    //     http_response_code_fs = false;
    // }
    http_response_code_fs = response_code;

    // isar
    response_code = 0;
    test_connection("http://isar.fs.lmu.de:6601", &response_code);
    std::cout << "Auto isar.fs.lmu.de connection test response code: " << response_code << std::endl;
    // if (response_code >= 200 && response_code < 400) {
    //     http_response_code_isar = true; 
    // }
    // else {
    //     http_response_code_isar = false;
    // }
    http_response_code_isar = response_code;

    response_code = 0;
    test_connection("https://api.telegram.org", &response_code);
    std::cout << "Auto api.telegram.org connection test response code: " << response_code << std::endl;
    http_response_code_telegram = response_code;
    if (http_response_code_telegram >= 200 && http_response_code_telegram < 400) {
        online = true;
    } else {
        online = false;
    }

    // Sleep for 60 seconds
    std::this_thread::sleep_for(std::chrono::seconds(60));
    // Restart the function
    auto_test_connections();
}

// Callback function:
// void timer_end() {
//     // do something
//     // std::lock_guard<std::mutex> lock(mtx);  // Don't need, non blocking write
//     std::cout << "doing funny things" << std::endl;

//     // Set the thread completed flag
//     is_thread_completed = true;
    
// }

