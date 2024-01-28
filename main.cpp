#include <stdio.h>
#include <iostream>
#include <cstdlib>
#include <fcntl.h>     // TODO: needed?
#include <sys/stat.h>  // TODO: needed?
#include <curl/curl.h>
#include <thread>
#ifdef __UNIX__
    #include <fstream>
    #include <string>
#endif
#ifdef __APPLE__
    #include <sys/sysctl.h>
    #include <ctime>
#endif

#include "imgui.h"  // ui
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#ifdef __APPLE__
    #include <SDL.h> // For macOS
    #include <CoreFoundation/CoreFoundation.h>
#else
    #include <SDL2/SDL.h> // For other platforms
#endif
// #include <SDL_opengl.h>
#include "glad/glad.h" // Include GLAD

// #include "loadpng.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "timer.h"


int http_response_code_wiki = 0; 
int http_response_code_b038 = 0;
std::thread timerThread;
bool online = true;

#ifdef __UNIX__
uint64_t getSystemUptime() {
    std::ifstream uptime_file("/proc/uptime");
    double uptime_seconds;
    uptime_file >> uptime_seconds;
    return static_cast<uint64_t>(uptime_seconds);
}
#endif
#ifdef __APPLE__
uint64_t getSystemUptime() {
    struct timeval boottime;
    int mib[2] = {CTL_KERN, KERN_BOOTTIME};
    size_t size = sizeof(boottime);

    if (sysctl(mib, 2, &boottime, &size, NULL, 0) != -1) {
        time_t bsec = boottime.tv_sec, csec = time(NULL);
        return static_cast<uint64_t>(difftime(csec, bsec));
    }
    return 0;
}
#endif

std::string formatUptime(uint64_t seconds) {
    uint64_t days = seconds / 86400;
    uint64_t hours = (seconds % 86400) / 3600;
    uint64_t minutes = (seconds % 3600) / 60;
    uint64_t secs = seconds % 60;
    char buffer[80];
    // sprintf(buffer, "Uptime: %llu d %llu h %llu m %llu s", days, hours, minutes, secs);
    snprintf(buffer, sizeof(buffer), "Uptime: %llu d %llu h %llu m %llu s", days, hours, minutes, secs);
    return std::string(buffer);
}

std::string format_timer(int seconds) {
    uint64_t hours = (seconds % 86400) / 3600;
    uint64_t minutes = (seconds % 3600) / 60;
    uint64_t secs = seconds % 60;
    char buffer[80];
    snprintf(buffer, sizeof(buffer), "Verbl. Anwesenheit: %llu h %llu m %llu s", hours, minutes, secs);
    return std::string(buffer);
}

void test_connection(const char* url, int* response_code) {
    CURL* curl = curl_easy_init();
    if (curl) {
        CURLcode res;

        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
        res = curl_easy_perform(curl);

        if (res == CURLE_OK) {
            long temp_response_code;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &temp_response_code);
            *response_code = static_cast<int>(temp_response_code);
        }

        curl_easy_cleanup(curl);
    }
}

int main() {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        printf("Error: %s\n", SDL_GetError());
        return -1;
    }

    // Setup window
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);

    // Create window with graphics context
    SDL_Window* window = SDL_CreateWindow("Anwesenheit", 
        SDL_WINDOWPOS_CENTERED, 
        SDL_WINDOWPOS_CENTERED, 
        320, 
        480, 
    #ifdef __APPLE__
        SDL_WINDOW_OPENGL);
    #else
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    #endif
        // SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
    // TODO: recalibrate mouse position  (don't need with SDL_WINDOW_FULLSCREEN)
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // Enable vsync

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        return -1;
    }

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    // Setup Platform/Renderer bindings
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 150");

    // variables for app
    bool transmit_duration = false;

    // Font for traffic light indicator
    // ImFont* font_normal = io.Fonts->AddFontFromFileTTF("./imgui-1.89.9/misc/fonts/ProggyClean.ttf", 13.0f);
    // ImFont* font_emoji = io.Fonts->AddFontFromFileTTF("./imgui-1.89.9/misc/fonts/NotoColorEmoji-Regular.ttf", 13.0f);
    // Merge fonts
    // ImVector<ImWchar> ranges;
    // ImFontGlyphRangesBuilder builder;
    // builder.AddRanges(io.Fonts->GetGlyphRangesDefault()); // Add default ranges
    // // builder.AddRanges(io.Fonts->GetGlyphRangesJapanese()); // Add more ranges if needed
    // builder.BuildRanges(&ranges); // Build the ranges
    // io.Fonts->AddFontFromFileTTF("./imgui-1.89.9/misc/fonts/ProggyClean.ttf", 13.0f, NULL, ranges.Data);
    // Define a range for emoji characters (for example, the most common block)
    // static const ImWchar icons_ranges[] = { 0x1F300, 0x1F64F, 0, }; // Emojis range
    // // Load font with the emoji range
    // ImFontConfig config;
    // config.MergeMode = true; // Enable merge mode to merge with the default font
    // io.Fonts->AddFontFromFileTTF("./imgui-1.89.9/misc/fonts/NotoColorEmoji-Regular.ttf", 13.0f, &config, icons_ranges);
    // io.Fonts->Build();
    // io.Fonts->AddFontFromFileTTF("./imgui-1.89.9/misc/fonts/NotoColorEmoji-Regular.ttf", 13.0f);
    // // static ImWchar ranges[] = { 0x1, 0x1FFFF, 0 };
    // static ImWchar ranges[] = { 0x20, 0xFFFF, 0 }; // This includes basic multilingual plane
    // static ImFontConfig cfg;
    // cfg.OversampleH = cfg.OversampleV = 1;
    // cfg.MergeMode = true;
    // // cfg.FontBuilderFlags |= ImGuiFreeTypeBuilderFlags_LoadColor;
    // io.Fonts->AddFontFromFileTTF("./imgui-1.89.9/misc/fonts/ProggyClean.ttf", 13.0f, &cfg, ranges);
    // io.Fonts->Build();

    int circle_width, circle_height, circle_channels;
    unsigned char* data_ci_r = stbi_load("./img/circle-r.png", &circle_width, &circle_height, &circle_channels, 4); // 4 for forced RGBA
    // check if data_ci_r is NULL
    if (!data_ci_r) {
        // Handle error (e.g., file not found or invalid format)
        std::cout << "data_ci_r is NULL" << std::endl;
    }
    unsigned char* data_ci_g = stbi_load("./img/circle-g.png", &circle_width, &circle_height, &circle_channels, 4); // 4 for forced RGBA
    unsigned char* data_ci_o = stbi_load("./img/circle-o.png", &circle_width, &circle_height, &circle_channels, 4); // 4 for forced RGBA
    if (!data_ci_r || !data_ci_g || !data_ci_o) {
        // Handle error (e.g., file not found or invalid format)
    }

    GLuint circle_r, circle_g, circle_o;
    glGenTextures(1, &circle_r);
    glGenTextures(1, &circle_g);
    glGenTextures(1, &circle_o);
    std::cout << "circle_r: " << circle_r << std::endl;
    std::cout << "circle_g: " << circle_g << std::endl;
    std::cout << "circle_o: " << circle_o << std::endl;
    // Setup red texture
    glBindTexture(GL_TEXTURE_2D, circle_r);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data_ci_r);
    // Setup red texture
    glBindTexture(GL_TEXTURE_2D, circle_g);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data_ci_g);
    // Setup orange texture
    glBindTexture(GL_TEXTURE_2D, circle_o);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data_ci_o);
    // glBindTexture(GL_TEXTURE_2D, circle_r);
    // glBindTexture(GL_TEXTURE_2D, circle_g);
    // glBindTexture(GL_TEXTURE_2D, circle_o);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    // // Setup red texture
    // glBindTexture(GL_TEXTURE_2D, circle_r);
    // // Set texture parameters and upload data...
    // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data_ci_r);
    // // Setup green texture
    // glBindTexture(GL_TEXTURE_2D, circle_g);
    // // Set texture parameters and upload data...
    // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data_ci_g);
    // // Setup orange texture
    // glBindTexture(GL_TEXTURE_2D, circle_o);
    // // Set texture parameters and upload data...
    // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, circle_width, circle_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data_ci_o);
    stbi_image_free(data_ci_r); // Free the image memory
    stbi_image_free(data_ci_g); // Free the image memory
    stbi_image_free(data_ci_o); // Free the image memory


    // style
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowTitleAlign = ImVec2(0.03f, 0.5f);
    style.WindowPadding = ImVec2(10, 10);
    style.FramePadding = ImVec2(4, 8);
    style.ItemSpacing = ImVec2(8, 8);
    style.ItemInnerSpacing = ImVec2(6, 14);  // TODO: finetune layout
    style.FrameRounding = 3.0f;
    style.ScrollbarSize = 20.0f;

    // Main loop
    bool done = false;
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) {
                std::cout << "Stopping any active countdowns" << std::endl;
                timer_active = false;
                if (timerThread.joinable()) {
                    timerThread.join();
                }
                std::cout << "Quitting" << std::endl;
                done = true;
            }
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(window))
                done = true;
        }

        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame(window);
        ImGui::NewFrame();

        // Here goes the ImGui code to create GUI elements

        ImGui::Begin("B 038", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove  | ImGuiWindowFlags_NoResize); // non collapsible, non movable
        ImGui::SetWindowPos(ImVec2(0, 0), ImGuiCond_Once);  // Make this window full screen  // TODO: remove once
        ImGui::SetWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y), ImGuiCond_Once);  // TODO: remove once
        ImGui::SetWindowFontScale(1.3f);  // TODO: finetune layout

        if (ImGui::CollapsingHeader("Anwesenheit", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TextWrapped("Bestimme, wie lange noch der Status \"Büro aktuell "
                "besetzt\" auf der GAF-Webseite öffentlich angezeigt werden soll.");
            ImGui::Spacing();

            ImGui::Separator();

            // status
            ImGui::Spacing();
            ImGui::Columns(2, "table1", false); // 4-ways, with border
            ImGui::TextWrapped("Live-Status:"); 
            // Q: How to use SameLine() with a little padding?
            
            ImGui::SameLine(0.0f, 15.0f);
            // ImGui::TextWrapped("🔴 🟢 ⚫️ 🟡 Büro [aktuell | noch 3 Stunden] [un]besetzt"); ImGui::NextColumn();  // TODO
            // ImGui::Image((void*)phrase_light_current, ImVec2(40, 40)); ImGui::NextColumn();
            // std::lock_guard<std::mutex> lock(circleMutex);
            if (!online) {
                ImGui::Image((void*)(intptr_t)circle_r, ImVec2(16, 16));
            } else if (timer_active) {
                ImGui::Image((void*)(intptr_t)circle_g, ImVec2(16, 16));
            } else {
                ImGui::Image((void*)(intptr_t)circle_o, ImVec2(16, 16));
            }
            ImGui::NextColumn();
            ImGui::TextWrapped("Büro aktuell %s", phrase_is_present); ImGui::NextColumn();
            ImGui::Columns(1);
            ImGui::Spacing();

            ImGui::Separator();

            ImGui::Spacing();

            // Buttons
            ImVec2 button_sz(40, 40);  // TODO
            float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
            ImGui::PushButtonRepeat(true);
            
            ImGui::TextWrapped("Verbleib. Zeit \nmit Anwesenheit:"); 

            ImGui::SameLine(0.0f, spacing);  // TODO: finetune layout
            if (ImGui::ArrowButton("##left", ImGuiDir_Down)) { 
                if (hour_counter > 0) { // this is just the hour_counter, not the remaining time
                    hour_counter--; 
                    // modify remaining time
                    if (seconds_remaining > 3600) {  // TODO seconds_remaining atomic
                        seconds_remaining -= 3600;
                    }
                    // Start the timer in a separate thread
                    // If a timer thread is already running, don't start a new one
                    // if (!timerThread.joinable()) {
                    //     // timer_active = false;
                    //     timerThread = std::thread(timer_start);
                    // }
                    
                    // 
                }
                else {
                    // "leave room" call here if hour_counter == 0
                    hour_counter = 0;
                    seconds_remaining = 0;  // timer_end() will be called, doesn't hurt
                }
            }

            ImGui::SameLine(0.0f, spacing);
            ImGui::TextWrapped(" %d h ", hour_counter);  // TODO: finetune layout

            ImGui::SameLine(250.0f, spacing);    // TODO: finetune layout
            if (ImGui::ArrowButton("##right", ImGuiDir_Up)) { 
                if (hour_counter < 24) {
                    hour_counter++; 
                    // Activate timer (needed when seconds_remaining == 0)
                    timer_active = true;
                    seconds_remaining += 3600;
                    // Start a new timer thread if there is none running yet or 
                    //      if the previous one has finished
                    if (is_thread_completed) {
                        if (timerThread.joinable()) {
                            timerThread.detach();  // Detach the thread if it is still running
                        }
                        is_thread_completed = false;  // Reset the flag
                        timerThread = std::thread(timer_start);  // Start a new timer
                    }
                }
            }

            ImGui::PopButtonRepeat();
            ImGui::Spacing();

            ImGui::Separator();

            ImGui::Spacing();
            ImGui::Checkbox(" Prognose anzeigen", &transmit_duration);
            ImGui::Spacing();
            ImGui::Spacing();
        }

        if (ImGui::CollapsingHeader("System"))
        {
            ImGui::Spacing();
            if (ImGui::Button("Statistiken")) {
                // ImGui::SetNextWindowBgAlpha(1.0f);
                ImGui::OpenPopup("Statistiken");
            }
            ImGui::SameLine(0.0f, 25.0f);
            if (ImGui::Button("Energieoptionen")) {
                // ImGui::SetNextWindowBgAlpha(1.0f);
                ImGui::OpenPopup("Energieoptionen");
                // Always center this window when appearing
                // ImVec2 center = ImGui::GetMainViewport()->GetCenter();
                // ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            }
            ImGui::Spacing();
        }

        // additional (modal) windows
        // stats
        ImGui::SetNextWindowBgAlpha(1.0f);  // TODO: remove white edge
        if (ImGui::BeginPopupModal("Statistiken", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize)) {
            ImGui::SetWindowPos(ImVec2(0, 0), ImGuiCond_Once);  // Make this window full screen  // TODO: remove once
            ImGui::SetWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y), ImGuiCond_Once);  // TODO: remove once

            ImGui::Spacing();
            uint64_t uptime = getSystemUptime();
            std::string uptimeStr = formatUptime(uptime);
            ImGui::Text("%s", uptimeStr.c_str());
            ImGui::Spacing();
            if (ImGui::Button("Verbindungstest", ImVec2(160,0))) { 
                    test_connection("https://wikipedia.org", &http_response_code_wiki);
                    test_connection("https://gaf.fs.lmu.de/b038", &http_response_code_b038);
            }
            if (http_response_code_wiki > 0 || http_response_code_b038 > 0) {
                ImGui::TextWrapped("HTTP Response from \nwikipedia.org:");
                if (http_response_code_wiki > 0 && http_response_code_wiki < 400) {
                    ImGui::Image((void*)(intptr_t)circle_g, ImVec2(16, 16));
                } else { 
                    ImGui::Image((void*)(intptr_t)circle_r, ImVec2(16, 16));
                }
                ImGui::SameLine(0.0f, 15.0f);
                ImGui::TextWrapped("%d", http_response_code_wiki);

                ImGui::TextWrapped("HTTP Response from \ngaf.fs.lmu.de/b038:");
                if (http_response_code_b038 > 0 && http_response_code_b038 < 400) {
                    ImGui::Image((void*)(intptr_t)circle_g, ImVec2(16, 16));
                    online = true;
                } else { 
                    ImGui::Image((void*)(intptr_t)circle_r, ImVec2(16, 16));
                }
                ImGui::SameLine(0.0f, 15.0f);
                ImGui::TextWrapped("%d", http_response_code_b038);

                ImGui::Spacing();

                ImGui::TextWrapped("Die Datenübertragung erfolgt an gaf.fs.lmu.de/b038");
                ImGui::Spacing();
                if (ImGui::Button("Cache leeren", ImVec2(160, 0))) {
                    http_response_code_wiki = 0;
                    http_response_code_b038 = 0;
                }
            }
            // std::cout << "HTTP response from wikipedia:  " << http_response_code;
            ImGui::Spacing();
            ImGui::Separator();

            ImGui::Spacing();
            ImGui::TextWrapped(format_timer(seconds_remaining).c_str());
            ImGui::Spacing();
            ImGui::Separator();

            ImGui::Spacing();
            if (ImGui::Button("Zurück", ImVec2(120, 0))) { ImGui::CloseCurrentPopup(); }
            ImGui::EndPopup();
        }

        // energy options
        ImGui::SetNextWindowBgAlpha(1.0f);  // TODO: remove white edge
        if (ImGui::BeginPopupModal("Energieoptionen", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove  | ImGuiWindowFlags_NoResize)) {
            ImGui::SetWindowPos(ImVec2(0, 0), ImGuiCond_Once);  // Make this window full screen  // TODO: remove once
            ImGui::SetWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y), ImGuiCond_Once);  // TODO: remove once

            ImGui::Spacing();
            ImGui::TextWrapped("Du sollst nicht das Gerät ausschalten.");
            ImGui::Spacing();

            ImGui::Separator();

            ImGui::Spacing();
            float availableWidth = ImGui::GetContentRegionAvail().x;
            if (ImGui::Button("Zurück", ImVec2(availableWidth, 80))) { 
		    ImGui::CloseCurrentPopup(); 
	    }
            if (ImGui::Button("Bildschirm dimmen", ImVec2(availableWidth, 80))) { 
		    ImGui::CloseCurrentPopup(); 
	    }
            if (ImGui::Button("Neustart", ImVec2(availableWidth, 80))) { 
		    ImGui::CloseCurrentPopup(); 
		    // Call the shutdown command
                    system("sudo shutdown -r now");
                    return 0;
	    }
            if (ImGui::Button("Ausschalten", ImVec2(availableWidth, 80))) { 
		    // ImGui::CloseCurrentPopup(); 
                    // Call the shutdown command
                    system("sudo shutdown now");
                    return 0;
	    }
            ImGui::EndPopup();
        }

        ImGui::End();

        // ImGui::ShowDemoWindow();

        // Rendering
        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(window);

    }

    // Cleanup imgui

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
