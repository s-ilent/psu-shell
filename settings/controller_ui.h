#pragma once
#include "controller_probe.h"
#include "raw_wizard.h"
#include "stick_calibration.h"
#include "stick_plot.h"
#include "controller_profile_ui.h"
#include "binding_ui.h"
namespace psupad
{
using u32 = std::uint32_t;
#include "../core/controller_rumble.h"
} // namespace psupad
// Included after the existing settings model and field renderer.
struct ControllerPage
{
    psupad::Probe probe;
    ProfileEditor profiles;
    psupad::RawWizard wizard;
    psupad::StickCalibration calibration;
    std::uint32_t last_device = 0;
    int action = 0;
    std::uint32_t raw_id = 0;
    std::vector<std::string> raw_bindings = std::vector<std::string>(20);
    void cancel()
    {
        probe.capture.cancel();
        wizard.cancel();
        calibration.cancel();
    }
    void stop()
    {
        cancel();
        probe.close();
        raw_id = last_device = 0;
        raw_bindings.assign(20, {});
    }
    static size_t index(const Config& c, const char* key)
    {
        for (size_t i = 0; i < c.fields.size(); ++i)
            if (c.fields[i].key == key &&
                (c.fields[i].section == "Controller" || c.fields[i].key == "ModernControllers"))
                return i;
        return c.fields.size();
    }
    static unsigned value(const Config& c, const ProfileEditor::Draft& draft, size_t i)
    {
        if (i >= c.fields.size())
            return 0;
        try
        {
            const auto& f = c.fields[i];
            const auto& v = draft[i];
            if (psuset::allowed(f, v))
                return unsigned(psuset::integer(v.value_or(f.defaults)));
            return unsigned(psuset::integer(f.defaults));
        }
        catch (...)
        {
            return 0;
        }
    }
    static void field(Config& c, ProfileEditor::Draft& draft, size_t i, bool modified = false)
    {
        if (i >= c.fields.size())
            return;
        ImGui::PushID(int(i));
        psuset::draw_choice_field(c.fields[i], draft[i], true, modified);
        ImGui::PopID();
    }
    void raw_editor(std::string& status, std::uint32_t now)
    {
        if (!probe.unmapped())
            return;
        if (raw_id != probe.selected)
        {
            wizard.cancel();
            raw_id = probe.selected;
            raw_bindings.assign(20, {});
        }
        auto layout = probe.layout();
        ImGui::TextWrapped(
            "Unknown SDL device. Move its controls to identify raw buttons (b), axes (a), and hats (h). Choose the "
            "corresponding standard inputs below. A tilde reverses an axis; + and - use one half-axis.");
        if (layout.buttons > 64 || layout.axes > 16 || layout.hats > 8)
        {
            ImGui::TextDisabled("Device exceeds mapping editor limits (64 buttons, 16 axes, 8 hats).");
            return;
        }
        psupad::RawSample sample;
        for (unsigned i = 0; i < layout.buttons; ++i)
            sample.buttons[i] = probe.raw_down(i);
        for (unsigned i = 0; i < layout.axes; ++i)
            sample.axes[i] = probe.raw_value(i);
        for (unsigned i = 0; i < layout.hats; ++i)
            sample.hats[i] = (unsigned char)probe.raw_direction(i);
        if (wizard.device)
        {
            wizard.sample(probe.selected, now, sample, true);
            raw_bindings = wizard.bindings;
        }
        if (!wizard.device)
        {
            if (ImGui::Button("Start guided mapping"))
            {
                cancel();
                wizard.begin(probe.selected, layout, now);
                raw_bindings = wizard.bindings;
            }
        }
        else
        {
            ImGui::Text("Step %u / 20: %s", wizard.step + 1, psupad::labels[wizard.step]);
            ImGui::TextWrapped("%s", wizard.message.c_str());
            if (wizard.step >= 14 && wizard.step < 18)
                ImGui::TextWrapped("Move the requested stick fully %s, then release.",
                                   wizard.step % 2 ? "down" : "right");
            if (wizard.step >= 18)
                ImGui::TextUnformatted("Pull the requested trigger fully, then release.");
            ImGui::BeginDisabled(!wizard.baseline_ready || wizard.step < 2);
            if (ImGui::Button("Skip this control"))
            {
                wizard.skip(now);
                raw_bindings = wizard.bindings;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button("Cancel wizard"))
                wizard.cancel();
        }
        if (!wizard.device && !wizard.message.empty())
            ImGui::TextWrapped("%s", wizard.message.c_str());
        ImGui::BeginDisabled(wizard.device != 0);
        std::string held = "Pressed:";
        for (unsigned i = 0; i < layout.buttons; ++i)
            if (sample.buttons[i])
                held += " b" + std::to_string(i);
        ImGui::TextWrapped("%s", held.c_str());
        std::string axes = "Axes:";
        for (unsigned i = 0; i < layout.axes; ++i)
            axes += " a" + std::to_string(i) + "=" + std::to_string(sample.axes[i]);
        ImGui::TextWrapped("%s", axes.c_str());
        std::string hats = "Hats:";
        for (unsigned i = 0; i < layout.hats; ++i)
            hats += " h" + std::to_string(i) + "=" + std::to_string(sample.hats[i]);
        ImGui::TextWrapped("%s", hats.c_str());
        if (ImGui::BeginTable("##raw-map", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                              ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 11)))
        {
            ImGui::TableSetupColumn("Standard input");
            ImGui::TableSetupColumn("Raw source");
            ImGui::TableHeadersRow();
            for (unsigned i = 0; i < 20; ++i)
            {
                ImGui::PushID(int(i));
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(psupad::labels[i]);
                ImGui::TableSetColumnIndex(1);
                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##source", raw_bindings[i].empty() ? "Unassigned" : raw_bindings[i].c_str()))
                {
                    for (const auto& s : psupad::raw_sources(layout, i >= 14, i >= 18))
                        if (ImGui::Selectable(s.empty() ? "Unassigned" : s.c_str(), s == raw_bindings[i]))
                            raw_bindings[i] = s;
                    ImGui::EndCombo();
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if (ImGui::Button("Save device mapping"))
        {
            try
            {
                if (game_running())
                    throw std::runtime_error("Close PSU before saving a device mapping.");
                auto name = std::find_if(probe.devices.begin(), probe.devices.end(),
                                         [&](const psupad::Device& d) { return d.id == raw_id; });
                if (name == probe.devices.end())
                    throw std::runtime_error("Device disconnected.");
                auto line = psupad::mapping(probe.selected_guid(), name->name, layout, raw_bindings);
                probe.install(line);
                status = probe.mapped() ? "Device mapping saved. Test the mapped controls below."
                                        : "Mapping saved; reconnect the device if it is not recognized.";
            }
            catch (const std::exception& e)
            {
                status = e.what();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear device mapping draft"))
            raw_bindings.assign(20, {});
        ImGui::EndDisabled();
        ImGui::TextDisabled(
            "Device mappings are saved immediately to psu-controller-mappings.txt; action bindings use Save changes.");
    }
    bool start_testing(Config& c, std::string& status)
    {
        if (probe.ready())
            return true;
        try
        {
            if (game_running())
                throw std::runtime_error("Close PSU before testing controllers here.");
            if (!probe.start(c.path.parent_path()))
            {
                status = probe.error;
                return false;
            }
            return true;
        }
        catch (const std::exception& e)
        {
            status = e.what();
            return false;
        }
    }
    void listen(Config& c, std::string& status, std::uint32_t& now, bool focus)
    {
        cancel();
        if (!focus)
        {
            status = "Focus the settings window to assign a button.";
            return;
        }
        const bool was_ready = probe.ready();
        if (!start_testing(c, status))
            return;
        // The active probe was already polled at the beginning of this frame.
        // A newly started probe needs one initial poll, not a second update.
        if (!was_ready)
            probe.poll(std::uint32_t(GetTickCount()), focus);
        now = std::uint32_t(GetTickCount());
        last_device = probe.selected;
        if (!probe.mapped())
        {
            status = probe.unmapped() ? "Map the connected controller in Controller testing first."
                                      : "Connect a controller, then select the action again.";
            return;
        }
        probe.capture.begin(probe.selected, now);
        status = "Release all controls, then press the desired button.";
    }
    bool draw(Config& c, HWND window, std::string& status, int jump = -1)
    {
        const auto backend = index(c, "ModernControllers");
        field(c, c.doc.draft, backend, backend < c.fields.size() && c.doc.base[backend] != c.doc.draft[backend]);
        if (jump == int(backend))
            ImGui::SetScrollHereY(.4f);
        if (value(c, c.doc.draft, backend) != 1)
        {
            if (probe.ready())
                stop();
            return false;
        }
        if (probe.ready())
            probe.poll(std::uint32_t(GetTickCount()), GetForegroundWindow() == window);
        if (last_device != probe.selected)
        {
            cancel();
            last_device = probe.selected;
        }
        bool focus = GetForegroundWindow() == window;
        auto now = std::uint32_t(GetTickCount());
        if (!profiles.selected.empty() && !ProfileEditor::has(c, profiles.selected))
        {
            profiles.selected.clear();
            cancel();
        }
        auto draw_profiles = [&]
        {
            psuset::theme::section("Action profiles");
            if (jump >= 0 && size_t(jump) < c.fields.size() && c.fields[size_t(jump)].section == profiles.selected &&
                c.fields[size_t(jump)].key == "Name")
                ImGui::SetScrollHereY(.1f);
            const auto guid = probe.mapped() ? probe.selected_guid() : std::string{};
            const auto serial = probe.mapped() ? probe.selected_serial() : std::string{};
            auto device = std::find_if(probe.devices.begin(), probe.devices.end(),
                                       [&](const psupad::Device& d) { return d.id == probe.selected; });
            if (profiles.choose(c, guid, serial, device == probe.devices.end() ? "Controller" : device->name, status))
                cancel();
            if (!profiles.selected.empty() && ImGui::Button("Inherit all action settings"))
            {
                cancel();
                profiles.inherit_all(c);
            }
        };
        ProfileEditor::Draft draft;
        if (!profiles.project(c, draft))
        {
            ImGui::TextWrapped("Invalid profile; remove it before editing.");
            draw_profiles();
            return true;
        }
        const auto before = draft;
        std::vector<bool> modified(c.fields.size());
        for (size_t i = 0; i < c.fields.size(); ++i)
        {
            const auto& f = c.fields[i];
            if (f.section != "Controller")
                continue;
            const auto j = profiles.selected.empty() ? i : ProfileEditor::field_index(c, profiles.selected, f.key);
            modified[i] = j < c.fields.size() && c.doc.base[j] != c.doc.draft[j];
        }
        psuset::theme::section("Bindings");
        swui::caption("Double-click an action to assign a button or trigger.");
        ImGui::SetNextItemWidth(std::min(swui::dp(220), ImGui::GetContentRegionAvail().x));
        if (ImGui::BeginCombo("##binding-preset", "Presets"))
        {
            if (ImGui::Selectable("Restore defaults"))
            {
                cancel();
                for (size_t i = 0; i < c.fields.size(); ++i)
                    if (c.fields[i].section == "Controller" && c.fields[i].key != "RadialMovement")
                        draft[i] = c.fields[i].defaults;
            }
            if (ImGui::Selectable("South confirm"))
            {
                cancel();
                draft[index(c, "Cancel")] = "2";
                draft[index(c, "Confirm")] = "1";
            }
            ImGui::EndCombo();
        }
        const auto rows = psuset::modern_action_indices(c.fields);
        if (rows.size() != CA_ACTIONS)
        {
            ImGui::TextUnformatted("Controller action schema is incomplete.");
            return true;
        }
        int selected_binding = int(rows[size_t(action)]);
        const auto before_bindings = draft;
        const bool activated =
            psuset::draw_binding_editor(c.fields, draft, rows, selected_binding,
                                        probe.capture.device ? selected_binding : -1, jump, nullptr, &modified);
        const auto chosen = std::find(rows.begin(), rows.end(), size_t(selected_binding));
        if (chosen != rows.end())
        {
            const int next_action = int(chosen - rows.begin());
            if (action != next_action || before_bindings != draft)
                cancel();
            action = next_action;
        }
        if (activated)
        {
            listen(c, status, now, focus);
        }
        if (probe.capture.device)
        {
            ImGui::TextWrapped("Listening for %s. %s", c.fields[rows[size_t(action)]].label.c_str(),
                               probe.capture.armed ? "Press one button or trigger." : "Release all controls first.");
            if (ImGui::Button("Cancel listening") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                cancel();
                status = "Button assignment cancelled.";
            }
        }
        else if (ImGui::Button("Listen for button"))
            listen(c, status, now, focus);
        const auto name_index = ProfileEditor::field_index(c, profiles.selected, "Name");
        const auto profile_label = profiles.selected.empty() ? std::string("Shared defaults")
                                   : name_index < c.fields.size()
                                       ? c.doc.draft[name_index].value_or("Controller profile")
                                       : std::string("Controller profile");
        ImGui::TextWrapped("Editing: %s", profile_label.c_str());
        psuset::theme::section("Stick and vibration settings");
        for (const char* key : {"MoveDeadZone", "CameraDeadZone", "TriggerThreshold", "CameraSensitivity",
                                "InvertCameraY", "RadialCamera", "RumbleStrength"})
        {
            const auto i = index(c, key);
            field(c, draft, i, i < modified.size() && modified[i]);
            if (jump == int(i))
                ImGui::SetScrollHereY(.4f);
        }
        psuset::theme::section("Controller testing");
        if (!probe.ready())
        {
            if (ImGui::Button("Detect and test controllers"))
                start_testing(c, status);
            if (!probe.error.empty())
                ImGui::TextWrapped("%s", probe.error.c_str());
        }
        else
        {
            if (ImGui::Button("Stop controller testing"))
            {
                stop();
            }
            else
            {
                auto dev = std::find_if(probe.devices.begin(), probe.devices.end(),
                                        [&](const psupad::Device& d) { return d.id == probe.selected; });
                const std::string current = dev == probe.devices.end() ? "No device" : dev->name;
                if (ImGui::BeginCombo("Connected device", current.c_str()))
                {
                    for (const auto& d : probe.devices)
                    {
                        ImGui::PushID(int(d.id));
                        const auto name = d.name + (d.mapped ? " (mapped)" : " (unmapped)");
                        if (ImGui::Selectable(name.c_str(), d.id == probe.selected))
                        {
                            cancel();
                            probe.select(d.id);
                            last_device = probe.selected;
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndCombo();
                }
                if (probe.devices.empty())
                    ImGui::TextDisabled("No controllers detected. Connect one; detection refreshes automatically.");
                if (focus && probe.unmapped())
                    raw_editor(status, now);
            }
        }
        if (probe.mapped() && focus)
        {
            const auto& a = probe.sample.axes;
            const auto bits = native_parser::ca_sources(probe.sample.buttons.data(), a.data(),
                                                        value(c, draft, index(c, "TriggerThreshold")));
            float x, y, rx, ry;
            const bool radial_move = true, radial_camera = value(c, draft, index(c, "RadialCamera")) != 0;
            const auto move_dead = value(c, draft, index(c, "MoveDeadZone")),
                       camera_dead = value(c, draft, index(c, "CameraDeadZone"));
            native_parser::ca_stick(a[0], a[1], move_dead, 100, radial_move, &x, &y);
            native_parser::ca_stick(a[2], a[3], camera_dead, value(c, draft, index(c, "CameraSensitivity")),
                                    radial_camera, &rx, &ry);
            if (value(c, draft, index(c, "InvertCameraY")))
                ry = -ry;
            psupad::draw_stick_plots(
                {native_parser::ca_unit(a[0]), native_parser::ca_unit(a[1]), x, y, move_dead, true},
                {native_parser::ca_unit(a[2]), native_parser::ca_unit(a[3]), rx, ry, camera_dead, radial_camera},
                swui::scale());
            ImGui::Text("Triggers: left %u%%   right %u%%", unsigned(std::max(0, int(a[4])) * 100 / 32767),
                        unsigned(std::max(0, int(a[5])) * 100 / 32767));
            if (calibration.device)
                calibration.sample(probe.selected, now, a.data(), bits, focus);
            if (calibration.device)
            {
                ImGui::TextWrapped("Calibrating: keep sticks centered and release all buttons.");
                ImGui::ProgressBar(std::min(1.f, float(now - calibration.started) / 2000.f),
                                   {std::min(swui::dp(320), ImGui::GetContentRegionAvail().x), 0});
                if (ImGui::Button("Cancel calibration"))
                    calibration.cancel();
            }
            else if (ImGui::Button("Measure stick dead zones"))
            {
                cancel();
                calibration.begin(probe.selected, now);
            }
            if (calibration.rejected)
                ImGui::TextWrapped("Calibration cancelled. Keep controls at rest and retry.");
            if (calibration.finished)
            {
                const unsigned move = calibration.suggested(0, radial_move),
                               camera = calibration.suggested(1, radial_camera);
                ImGui::Text("Suggested dead zones: movement %u%%, camera %u%%", move, camera);
                if (ImGui::Button("Apply suggested dead zones"))
                {
                    draft[index(c, "MoveDeadZone")] = std::to_string(move);
                    draft[index(c, "CameraDeadZone")] = std::to_string(camera);
                    calibration.cancel();
                    status = "Dead zones staged; save changes to apply.";
                }
            }
            const auto strength = value(c, draft, index(c, "RumbleStrength"));
            ImGui::BeginDisabled(!focus || !strength);
            if (ImGui::Button("Test vibration (250 ms)"))
            {
                cancel();
                status = probe.test_pulse(psupad::ca_rumble_amplitude(5000, strength))
                             ? "Vibration test sent."
                             : "Vibration unavailable on this controller or SDL backend.";
            }
            ImGui::EndDisabled();
            std::string active = "Held actions:";
            for (unsigned i = 0; i < CA_ACTIONS; ++i)
            {
                auto k = index(c, native_parser::ca_keys[i]);
                auto src = value(c, draft, k);
                if (src && src <= CA_SOURCES && (bits & (1u << (src - 1))))
                    active += " " + c.fields[k].label + ";";
            }
            ImGui::TextWrapped("%s", active.c_str());
            if (probe.capture.device)
            {
                auto src = probe.capture.sample(probe.selected, now, bits, focus);
                if (!src && !probe.capture.device)
                    status = "Button assignment timed out or was cancelled.";
                if (src)
                {
                    auto i = index(c, native_parser::ca_keys[action]);
                    auto v = std::to_string(src);
                    if (i < c.fields.size() && psuset::allowed(c.fields[i], psuset::Value(v)))
                    {
                        if (action < 2)
                        {
                            auto other = index(c, native_parser::ca_keys[1 - action]);
                            if (value(c, draft, other) == src)
                            {
                                auto previous = value(c, draft, i);
                                if (!previous || previous == src)
                                {
                                    status = "Confirm and cancel must be distinct; choose a different control.";
                                    src = 0;
                                }
                                else
                                    draft[other] = std::to_string(previous);
                            }
                        }
                        if (src)
                        {
                            draft[i] = v;
                            status = c.fields[i].label + " assigned to " + psuset::value_label(c.fields[i], draft[i]) +
                                     ". Save changes to apply.";
                        }
                    }
                }
            }
        }
        profiles.commit(c, before, draft, status);
        draw_profiles();
        return true;
    }
};
