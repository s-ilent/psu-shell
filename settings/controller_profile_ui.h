#pragma once
#include "controller_profile_model.h"
struct ProfileEditor
{
    using Draft = decltype(Config{}.doc.draft);
    std::string selected;
    static size_t field_index(const Config& c, const std::string& section, const std::string& key)
    {
        return psupad::profile_field(c.fields, section, key);
    }
    static const char* key(unsigned n)
    {
        return native_parser::ca_profile_keys[n];
    }
    static bool snapshot(const Config& c, const Draft& draft, native_parser::CaConfig& out)
    {
        native_parser::ca_defaults_init(&out);
        try
        {
            for (unsigned n = 0; n < CA_PROFILE_VALUES; ++n)
            {
                auto i = field_index(c, "Controller", key(n));
                if (i == c.fields.size() || !psuset::allowed(c.fields[i], draft[i]))
                    return false;
                int v = psuset::integer(draft[i].value_or(c.fields[i].defaults));
                if (v < 0 || !native_parser::ca_profile_set(&out, n, unsigned(v)))
                    return false;
            }
        }
        catch (...)
        {
            return false;
        }
        return native_parser::ca_valid(&out) != 0;
    }
    static void apply(const Config& c, Draft& draft, const std::string& section)
    {
        for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
        {
            auto i = field_index(c, section, key(n)), j = field_index(c, "Controller", key(n));
            if (i < c.fields.size() && j < c.fields.size() && c.doc.draft[i])
                draft[j] = c.doc.draft[i];
        }
    }
    bool parent(const Config& c, Draft& draft) const
    {
        draft = c.doc.draft;
        if (selected.empty())
            return true;
        native_parser::CaIdentity id{};
        if (!psupad::identity(selected, id))
            return false;
        if (id.serial_len)
        {
            id.serial_len = 0;
            apply(c, draft, psupad::section_name(id));
        }
        for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
        {
            auto i = field_index(c, "Controller", key(n));
            if (i == c.fields.size())
                return false;
            if (!draft[i])
                draft[i] = c.fields[i].defaults;
        }
        return true;
    }
    bool project(const Config& c, Draft& draft) const
    {
        if (!parent(c, draft))
            return false;
        if (!selected.empty())
            apply(c, draft, selected);
        return true;
    }
    static bool has(const Config& c, const std::string& section)
    {
        return psupad::active(c.fields, c.doc.draft, section);
    }
    void create(Config& c, const std::string& section, const std::string& name)
    {
        psupad::add_fields(c.fields, section);
        c.doc.base.resize(c.fields.size());
        c.doc.draft.resize(c.fields.size());
        c.doc.draft[field_index(c, section, "Name")] = psupad::profile_name(name);
        selected = section;
    }
    bool choose(Config& c, const std::string& guid, const std::string& serial, const std::string& name,
                std::string& status)
    {
        native_parser::CaIdentity connected{};
        const bool valid = native_parser::ca_guid_parse(guid.data(), guid.data() + guid.size(), &connected.guid) != 0;
        std::string model, unit;
        if (valid)
        {
            model = psupad::section_name(connected);
            native_parser::ca_identity_serial(&connected, serial.c_str());
            if (connected.serial_len)
                unit = psupad::section_name(connected);
        }
        bool changed = false;
        if (!selected.empty() && !has(c, selected))
        {
            selected.clear();
            changed = true;
        }
        auto label = [&](const std::string& section)
        {
            auto i = field_index(c, section, "Name");
            auto title = i < c.fields.size() ? c.doc.draft[i].value_or(section) : section;
            return title + (section.find(".serial.") != std::string::npos ? " (individual)" : " (model)");
        };
        if (ImGui::BeginCombo("Action profile", selected.empty() ? "Shared defaults" : label(selected).c_str()))
        {
            if (ImGui::Selectable("Shared defaults", selected.empty()))
            {
                selected.clear();
                changed = true;
            }
            for (const auto& f : c.fields)
                if (f.key == "Name" && f.section.rfind("Controller.", 0) == 0 && has(c, f.section))
                {
                    ImGui::PushID(f.section.c_str());
                    if (ImGui::Selectable(label(f.section).c_str(), selected == f.section))
                    {
                        selected = f.section;
                        changed = true;
                    }
                    ImGui::PopID();
                }
            ImGui::EndCombo();
        }
        swui::help_tip("Profiles inherit shared settings. Individual profiles also inherit the model profile.");
        if (valid)
        {
            if (ImGui::Button(has(c, model) ? "Edit connected model profile" : "Create connected model profile"))
            {
                if (has(c, model))
                    selected = model;
                else
                    create(c, model, name);
                changed = true;
            }
            if (!unit.empty())
            {
                ImGui::SameLine();
                if (ImGui::Button(has(c, unit) ? "Edit individual controller" : "Create individual controller profile"))
                {
                    if (has(c, unit))
                        selected = unit;
                    else
                        create(c, unit, name + " (individual)");
                    changed = true;
                }
            }
            else
                ImGui::TextDisabled("No reliable serial reported; model profile only.");
        }
        if (!selected.empty())
        {
            auto i = field_index(c, selected, "Name");
            char text[CA_NAME_MAX + 1]{};
            auto old = c.doc.draft[i].value_or("");
            old.copy(text, CA_NAME_MAX);
            if (ImGui::InputText(c.doc.base[i] != c.doc.draft[i] ? "Profile name *###profile-name"
                                                                 : "Profile name###profile-name",
                                 text, sizeof(text)))
                c.doc.draft[i] = std::string(text);
            if (!psuset::allowed(c.fields[i], c.doc.draft[i]))
                ImGui::TextUnformatted("Enter a non-empty valid UTF-8 name without leading/trailing spaces.");
            if (ImGui::Button("Remove selected profile"))
            {
                for (size_t j = 0; j < c.fields.size(); j++)
                    if (c.fields[j].section == selected)
                        c.doc.draft[j].reset();
                selected.clear();
                changed = true;
                status = "Profile removal staged; save changes to apply.";
            }
            else if (valid && selected != model && selected != unit)
                ImGui::TextDisabled("Preview uses edited profile, not connected device's automatic profile.");
        }
        return changed;
    }
    void commit(Config& c, const Draft& before, const Draft& after, std::string& status) const
    {
        if (before == after)
            return;
        if (selected.empty())
        {
            for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
            {
                auto i = field_index(c, "Controller", key(n));
                if (i < c.fields.size())
                    c.doc.draft[i] = after[i];
            }
            return;
        }
        Draft inherited;
        if (!parent(c, inherited))
            return;
        Draft effective = after;
        for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
        {
            auto i = field_index(c, "Controller", key(n));
            if (!effective[i])
                effective[i] = inherited[i];
        }
        native_parser::CaConfig next;
        if (!snapshot(c, effective, next))
        {
            status = "Profile change rejected: confirm and cancel must be distinct and assigned.";
            return;
        }
        for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
        {
            auto i = field_index(c, "Controller", key(n)), j = field_index(c, selected, key(n));
            if (before[i] != after[i])
                c.doc.draft[j] = effective[i] == inherited[i] ? psuset::Value{} : effective[i];
        }
    }
    void inherit_all(Config& c)
    {
        if (selected.empty())
            return;
        for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
            c.doc.draft[field_index(c, selected, key(n))].reset();
    }
};
