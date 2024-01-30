#pragma once
#include <fstream>
#include <string>

std::string previous_status;

void write_status(std::string status) {
    if (previous_status == status) {
        // Don't write to file
        // std::cout << "Status has not changed, not writing to file." << std::endl;
        return;
    }
    else {
        // Update previous status
        previous_status = status;
    }

    // Create an ofstream object for file writing
    #ifdef __UNIX__
    std::ofstream file("./anwesenheit_status.txt");
    #endif
    #ifdef __APPLE__
    std::ofstream file("./anwesenheit_status.txt");
    #endif

    // Check if the file is open and ready for writing
    if (file.is_open()) {
        // Write the string to the file
        file << status << std::endl;
        std::cout << "Wrote status to file: " << status << std::endl;

        // Close the file
        file.close();
    } else {
        // Handle the error (e.g., file couldn't be opened)
        std::cerr << "Unable to open anwesenheit status file for writing." << std::endl;
    }
}
