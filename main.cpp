#include "imgui.h"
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
        800, 
        480, 
        // SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);  // TODO: or SDL_WINDOW_FULLSCREEN_DESKTOP ?
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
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

    // Main loop
    bool done = false;
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                done = true;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(window))
                done = true;
        }

        // imgui helper functions
        // ...

        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame(window);
        ImGui::NewFrame();

        // Here goes the ImGui code to create GUI elements

        ImGui::Begin("B 038", NULL, ImGuiWindowFlags_NoCollapse); // non collapsible

        // Make thie window full screen  // TODO: production
        // ImGui::SetWindowPos(ImVec2(0, 0));
        // ImGui::SetWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y));

        if (ImGui::CollapsingHeader("Anwesenheit", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TextWrapped("Einstellen, wie lange noch der Status \"Büro aktuell "
                "besetzt\" auf der GAF-Webseite öffentlich angezeigt werden soll.");
            // ImGui::Separator();

            // status
            ImGui::Separator();
            ImGui::Columns(2, "table1"); // 4-ways, with border
            ImGui::TextWrapped("Live-Status"); ImGui::NextColumn();
            ImGui::TextWrapped("🔴 🟢 ⚫️ 🟡 Büro [noch 3 Stunden] [un]besetzt"); ImGui::NextColumn();  // TODO
            ImGui::TextWrapped("Verbleibende Zeit mit Anwesenheit"); ImGui::NextColumn();
            ImGui::TextWrapped("3 Stunden "); ImGui::NextColumn();  // TODO
            ImGui::Columns(1);
            ImGui::Separator();

            ImGui::Spacing();

            ImGui::Separator();
            // Buttons:
            ImVec2 button_sz(130, 40);
            // Save the original font scale
            float originalFontScale = ImGui::GetIO().FontGlobalScale;
            // Increase font scale
            ImGui::GetIO().FontGlobalScale = 1.5f; // Adjust this value as needed
            // Buttons
            static int counter = 0;
            float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
            ImGui::PushButtonRepeat(true);
            // if (ImGui::ArrowButton("##left", ImGuiDir_Left)) { counter--; }
            if (ImGui::Button("- 1 Stunde", button_sz)) { counter--; }
            ImGui::SameLine(0.0f, spacing);
            // ImGui::Text("%d", counter);
            // ImGui::SameLine(0.0f, spacing);
            // if (ImGui::ArrowButton("##right", ImGuiDir_Right)) { counter++; }
            if (ImGui::Button("+ 1 Stunde", button_sz)) { counter++; }
            ImGui::PopButtonRepeat();
            // Reset to original font scale
            // ImGui::GetIO().FontGlobalScale = originalFontScale;
            ImGui::Separator();

            ImGui::Spacing();

            ImGui::Separator();
            ImGui::Checkbox("Verbleibende Zeit übertragen", &transmit_duration);
            ImGui::Separator();
        }

        ImGui::End();

        ImGui::ShowDemoWindow();

        // Rendering
        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
