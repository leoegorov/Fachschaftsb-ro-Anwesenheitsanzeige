#pragma once
#include <fstream>
#include <string>

void write_status(std::string status) {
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

        // Close the file
        file.close();
    } else {
        // Handle the error (e.g., file couldn't be opened)
        std::cerr << "Unable to open anwesenheit status file for writing." << std::endl;
    }
}
