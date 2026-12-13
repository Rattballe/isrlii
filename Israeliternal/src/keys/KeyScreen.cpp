#include "KeyScreen.hpp"
#include "KeySystem.hpp"

#include <external/imgui/imgui.h>
#include <string>

static bool g_authenticated = false;

bool KeyScreen::IsAuthenticated() {
    return g_authenticated;
}

bool KeyScreen::Render() {
    // If already authenticated this session, skip
    if (g_authenticated)
        return true;

    // Check saved auth file
    if (Keys::CheckAuth()) {
        g_authenticated = true;
        return true;
    }

    // -------------------------------------------------------
    // Draw a subtle transparent background dimming
    // -------------------------------------------------------
    auto& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.40f));
    ImGui::Begin("##bg_blocker", nullptr,
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoInputs     |
        ImGuiWindowFlags_NoNav        |
        ImGuiWindowFlags_NoMove       |
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::End();
    ImGui::PopStyleColor();

    // -------------------------------------------------------
    // Key entry window — centered
    // -------------------------------------------------------
    static char key_buf[64] = {};
    static std::string error_msg = "";
    static bool show_success = false;

    const float win_w = 420.f;
    const float win_h = 230.f;
    ImGui::SetNextWindowPos(
        ImVec2((io.DisplaySize.x - win_w) * 0.5f,
               (io.DisplaySize.y - win_h) * 0.5f),
        ImGuiCond_Always
    );
    ImGui::SetNextWindowSize(ImVec2(win_w, win_h), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(1.f);

    ImGui::PushStyleColor(ImGuiCol_WindowBg,   ImVec4(0.08f, 0.08f, 0.09f, 1.f));
    ImGui::PushStyleColor(ImGuiCol_Border,     ImVec4(0.3f,  0.3f,  0.3f,  1.f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,    ImVec4(0.14f, 0.14f, 0.14f, 1.f));
    ImGui::PushStyleColor(ImGuiCol_Button,     ImVec4(0.18f, 0.18f, 0.22f, 1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.25f, 0.35f, 1.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,  4.f);

    ImGui::Begin("##key_screen", nullptr,
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize   |
        ImGuiWindowFlags_NoMove     |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoBringToFrontOnFocus);

    // Title
    ImGui::Spacing();
    ImGui::SetCursorPosX((win_w - ImGui::CalcTextSize("israeli cheeto").x) * 0.5f);
    ImGui::TextColored(ImVec4(1.f, 0.35f, 0.35f, 1.f), "israeli cheeto");

    ImGui::SetCursorPosX((win_w - ImGui::CalcTextSize("Enter your license key to continue").x) * 0.5f);
    ImGui::TextDisabled("Enter your license key to continue");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Key input box
    ImGui::Text("License Key:");
    ImGui::SetNextItemWidth(-1.f);
    bool pressed_enter = ImGui::InputText("##key_input", key_buf, sizeof(key_buf),
        ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::Spacing();

    // Activate button
    bool pressed_btn = ImGui::Button("Activate", ImVec2(-1.f, 32.f));

    if (pressed_enter || pressed_btn) {
        std::string result = Keys::RedeemKey(std::string(key_buf));
        if (result.empty()) {
            show_success  = true;
            error_msg     = "";
            g_authenticated = true;
        } else {
            error_msg     = result;
            show_success  = false;
        }
    }

    ImGui::Spacing();

    if (!error_msg.empty())
        ImGui::TextColored(ImVec4(1.f, 0.3f, 0.3f, 1.f), "%s", error_msg.c_str());

    if (show_success) {
        std::string msg = "Authenticated! Time remaining: " + Keys::TimeRemainingStr();
        ImGui::TextColored(ImVec4(0.3f, 1.f, 0.5f, 1.f), "%s", msg.c_str());
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::SetCursorPosX((win_w - ImGui::CalcTextSize("Made by: IsraeliCheeto Devs").x) * 0.5f);
    ImGui::TextDisabled("Made by: IsraeliCheeto Devs");

    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);

    return g_authenticated;
}
