// The behaviour of the controls of the library when a COM client creates them
// (see wfc/ocx/class_factory.hpp). The rules themselves are the library's
// models, which the WFC evaluator uses too. Windows only; internal to the WFC
// libraries.

#ifndef WFC_MSCOMCTL_COM_BEHAVIOUR_HPP
#define WFC_MSCOMCTL_COM_BEHAVIOUR_HPP

#include "com_collections.hpp"
#include "com_input.hpp"

#include <wfc/mscomctl/images.hpp>
#include <wfc/mscomctl/range.hpp>
#include <wfc/ocx/class_factory.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace wfc::mscomctl {

// A ProgressBar (Single properties) or a Slider (Long properties) keeps Min,
// Max and Value in its range model: the range stays ordered, Value is kept
// inside it. ProgressBar refuses an out-of-range assignment with error 380.
// Slider clamps it and raises Change when its effective Value changes.
// The two ProgressBar layout options keep their Long Automation type.
class RangeBehaviour final : public wfc::com::Behaviour {
public:
    RangeBehaviour(const double minimum, const double maximum,
                   const bool slider)
        : model_(minimum, maximum, 0.0, slider), slider_(slider) {}

    HRESULT put(const std::string& member, const Index&, const VARIANT& value,
                long* error, std::vector<std::string>* events) override {
        long* const setting = integer_property(member);
        if (member != "min" && member != "max" && !is_value(member) &&
            setting == nullptr) {
            return S_FALSE;
        }
        VARIANT number;
        VariantInit(&number);
        const bool integer = slider_ || setting != nullptr;
        const HRESULT converted =
            VariantChangeType(&number, const_cast<VARIANT*>(&value), 0,
                              static_cast<VARTYPE>(integer ? VT_I4 : VT_R4));
        if (converted != S_OK) {
            *error = converted == DISP_E_OVERFLOW ? 6 : 13;
            return E_FAIL;
        }
        const double wanted = integer ? static_cast<double>(number.lVal)
                                      : static_cast<double>(number.fltVal);
        if (!std::isfinite(wanted) ||
            (setting != nullptr && (wanted < 0 || (!slider_ && wanted > 1)))) {
            *error = 380;
            return E_FAIL;
        }
        if (setting != nullptr) {
            *setting = number.lVal;
            return S_OK;
        }
        const auto outcome = member == "min"   ? model_.set_min(wanted)
                             : member == "max" ? model_.set_max(wanted)
                                               : model_.set_value(wanted);
        if (!outcome.valid) {
            *error = 380;  // invalid property value
            return E_FAIL;
        }
        if (slider_ && outcome.changed) {
            events->push_back("Change");
        }
        return S_OK;
    }

    HRESULT get(const std::string& member, const Index&, VARIANT* result,
                long*) override {
        if (const auto* const setting = integer_property(member)) {
            result->vt = VT_I4;
            result->lVal = *setting;
            return S_OK;
        }
        double number = 0.0;
        if (member == "min") {
            number = model_.min();
        } else if (member == "max") {
            number = model_.max();
        } else if (is_value(member)) {
            number = model_.value();
        } else {
            return S_FALSE;
        }
        if (slider_) {
            result->vt = VT_I4;
            result->lVal = static_cast<long>(number);
        } else {
            result->vt = VT_R4;
            result->fltVal = static_cast<float>(number);
        }
        return S_OK;
    }

private:
    bool is_value(const std::string& member) const {
        return member == "value" ||
               member == (slider_ ? "_value" : "controldefault");
    }

    long* integer_property(const std::string& member) {
        if (slider_) {
            if (member == "smallchange") {
                return &small_change_;
            }
            return member == "largechange" ? &large_change_ : nullptr;
        }
        if (member == "orientation") {
            return &orientation_;
        }
        return member == "scrolling" ? &scrolling_ : nullptr;
    }

    RangeModel model_;
    bool slider_;
    long small_change_ = 1;
    long large_change_ = 5;
    long orientation_ = 0;
    long scrolling_ = 0;
};

// A control with collections (TabStrip.Tabs, StatusBar.Panels,
// Toolbar.Buttons, TreeView.Nodes, ListView.ListItems and ColumnHeaders,
// ImageList.ListImages, ImageCombo.ComboItems): the property of that name
// answers the collection, which is late bound (com_collections.hpp). A control
// whose items can be selected (a TabStrip, a TreeView, an ImageCombo) also
// keeps SelectedItem and raises the events of a selection made by the program;
// an ImageCombo keeps Text, SelStart, SelLength and SelText with the selection;
// a TreeView keeps Sorted and PathSeparator; an ImageList keeps its size; and
// a control given an ImageList binds it, so its images can then only grow.
class CollectionBehaviour : public wfc::com::Behaviour {
public:
    struct Entry {
        const char* property;  // lower case
        const com::KindSpec* kind;
    };

    explicit CollectionBehaviour(const std::vector<Entry>& entries) {
        for (const Entry& entry : entries) {
            Held held;
            held.property = entry.property;
            held.state = std::make_shared<com::ListState>(*entry.kind);
            held.collection = new com::CollectionObject(held.state);
            held_.push_back(std::move(held));
        }
    }

    ~CollectionBehaviour() override {
        for (Held& held : held_) {
            held.collection->Release();
        }
    }

    void attach(std::function<void(const std::string&, std::vector<VARIANT>&)>
                    raiser) override {
        for (Held& held : held_) {
            held.state->raise = raiser;
        }
    }

    HRESULT get(const std::string& member, const Index& index, VARIANT* result,
                long* error) override {
        for (Held& held : held_) {
            if (member != held.property) {
                continue;
            }
            if (index.count == 1U) {
                // `Tabs(1)` is `Tabs.Item(1)`.
                EXCEPINFO exception{};
                const HRESULT outcome = held.collection->item(
                    index.arguments[0], result, &exception);
                if (outcome == DISP_E_EXCEPTION) {
                    *error = exception.scode & 0xFFFF;
                    SysFreeString(exception.bstrSource);
                    SysFreeString(exception.bstrDescription);
                    return E_FAIL;
                }
                return outcome;
            }
            result->vt = VT_DISPATCH;
            result->pdispVal = held.collection;
            held.collection->AddRef();
            return S_OK;
        }
        const auto selectable = selectable_state();
        if (member == "selecteditem" && selectable != nullptr) {
            if (selectable->selected == nullptr) {
                com::detail::set_nothing(result);
                return S_OK;
            }
            result->vt = VT_DISPATCH;
            result->pdispVal =
                new com::ItemObject(selectable, selectable->selected);
            return S_OK;
        }
        if (const auto combo = state_of_kind("ComboItem")) {
            if (member == "text") {
                return text_result(combo->text, result);
            }
            if (member == "seltext") {
                return text_result(selected_text(combo->text, combo->sel_start,
                                                 combo->sel_length),
                                   result);
            }
            if (member == "selstart" || member == "sellength") {
                result->vt = VT_I4;
                result->lVal =
                    static_cast<LONG>(member == "selstart" ? combo->sel_start
                                                           : combo->sel_length);
                return S_OK;
            }
        }
        if (const auto headers = state_of_kind("ColumnHeader");
            headers != nullptr && member == "sortkey") {
            result->vt = VT_I2;
            result->iVal = static_cast<SHORT>(headers->sort_key);
            return S_OK;
        }
        if (const auto images = state_of_kind("ListImage");
            images != nullptr && images->image_width > 0 &&
            (member == "imagewidth" || member == "imageheight")) {
            result->vt = VT_I2;
            result->iVal = member == "imagewidth" ? images->image_width
                                                  : images->image_height;
            return S_OK;
        }
        return S_FALSE;
    }

    HRESULT put(const std::string& member, const Index&, const VARIANT& value,
                long* error, std::vector<std::string>* events) override {
        if (read_only(member)) {
            *error = 383;
            return E_FAIL;
        }
        record_flag(member, value);
        if (member == "imagelist" || member == "icons" ||
            member == "smallicons" || member == "hotimagelist" ||
            member == "disabledimagelist" || member == "columnheadericons") {
            bind_image_list(value);  // and the control stores it as usual
            return S_FALSE;
        }
        if (const auto tree = state_of_kind("Node")) {
            if (member == "pathseparator") {
                VARIANT text;
                if (com::detail::coerce('s', value, &text)) {
                    tree->path_separator = com::detail::narrow(text.bstrVal);
                    VariantClear(&text);
                }
                return S_FALSE;
            }
            if (member == "sorted") {
                VARIANT flag;
                if (com::detail::coerce('b', value, &flag)) {
                    tree->sorted = flag.boolVal != VARIANT_FALSE;
                    if (tree->sorted) {
                        com::sort_siblings(tree->roots);
                        for (const auto& node : tree->items) {
                            com::sort_siblings(node->kids);
                        }
                    }
                }
                return S_FALSE;
            }
        }
        if (const auto images = state_of_kind("ListImage");
            images != nullptr &&
            (member == "imagewidth" || member == "imageheight")) {
            if (!image_size_settable(images->items.size())) {
                *error = 35614;  // read-only after images are added
                return E_FAIL;
            }
            return S_FALSE;
        }
        if (const auto headers = state_of_kind("ColumnHeader");
            headers != nullptr && member == "sortkey") {
            long key = 0;
            if (!com::detail::to_long(value, &key)) {
                *error = 13;
                return E_FAIL;
            }
            if (!valid_sort_key(key, headers->items.size())) {
                *error = 380;
                return E_FAIL;
            }
            headers->sort_key = key;
            return S_OK;
        }
        if (const auto combo = state_of_kind("ComboItem")) {
            const HRESULT handled = put_combo(*combo, member, value, events);
            if (handled != S_FALSE) {
                return handled;
            }
        }
        const auto state = selectable_state();
        if (member != "selecteditem" || state == nullptr) {
            return S_FALSE;
        }
        VARIANT plain;
        VariantInit(&plain);
        if (VariantCopyInd(&plain, &value) != S_OK) {
            *error = 13;
            return E_FAIL;
        }
        HRESULT outcome = S_OK;
        if (plain.vt == VT_DISPATCH && plain.pdispVal == nullptr) {
            state->selected.reset();  // Nothing
        } else {
            com::ItemObject* item = nullptr;
            if (plain.vt == VT_DISPATCH &&
                plain.pdispVal->QueryInterface(
                    com::detail::kItemIid, reinterpret_cast<void**>(&item)) ==
                    S_OK) {
                const auto& items = state->items;
                if (item->state() == state &&
                    std::find(items.begin(), items.end(), item->data()) !=
                        items.end()) {
                    com::select_item_notify(*state, item->data());
                } else {
                    *error = 13;  // not an item of this control
                    outcome = E_FAIL;
                }
                item->Release();
            } else {
                *error = 13;
                outcome = E_FAIL;
            }
        }
        VariantClear(&plain);
        return outcome;
    }

    // The input of the user (com_input.hpp).
    HRESULT input(const std::string& action,
                  const std::string& argument) override {
        for (const char* kind :
             {"Tab", "Panel", "Button", "Node", "ListItem", "ComboItem"}) {
            if (const auto state = state_of_kind(kind)) {
                if (com::input::key_or_mouse(state, action, argument)) {
                    return S_OK;
                }
                break;
            }
        }
        if (const auto tabs = state_of_kind("Tab")) {
            com::input::tab_input(tabs, action, argument);
        } else if (const auto panels = state_of_kind("Panel")) {
            com::input::panel_input(panels, action, argument);
        } else if (const auto buttons = state_of_kind("Button")) {
            com::input::button_input(buttons, action, argument);
        } else if (const auto tree = state_of_kind("Node")) {
            com::input::tree_input(tree, action, argument);
        } else if (const auto list = state_of_kind("ListItem")) {
            com::input::list_input(list, state_of_kind("ColumnHeader"), action,
                                   argument);
        } else if (const auto combo = state_of_kind("ComboItem")) {
            if (action == "type") {
                // The user types: ignored while the control is locked.
                if (!combo->locked) {
                    std::vector<std::string> events;
                    VARIANT text;
                    VariantInit(&text);
                    const std::wstring wide(argument.begin(), argument.end());
                    text.vt = VT_BSTR;
                    text.bstrVal = SysAllocString(wide.c_str());
                    static_cast<void>(put_combo(*combo, "text", text, &events));
                    VariantClear(&text);
                    for (const std::string& name : events) {
                        combo->emit(name.c_str());
                    }
                }
            } else {
                com::input::combo_input(combo, action, argument);
            }
        } else {
            return S_FALSE;
        }
        return S_OK;
    }

protected:
    // The properties of the control that its input depends on.
    void record_flag(const std::string& member, const VARIANT& value) {
        long number = 0;
        const bool numeric = com::detail::to_long(value, &number);
        for (Held& held : held_) {
            com::ListState& state = *held.state;
            if (member == "labeledit" && numeric) {
                state.label_edit = static_cast<double>(number);
            } else if (member == "multiselect") {
                state.multi_select = numeric && number != 0;
            } else if (member == "singlesel") {
                state.single_sel = numeric && number != 0;
            } else if (member == "checkboxes") {
                state.checkboxes = numeric && number != 0;
            } else if (member == "allowcustomize") {
                state.allow_customize = numeric && number != 0;
            } else if (member == "locked") {
                state.locked = numeric && number != 0;
            }
        }
    }

private:
    struct Held {
        std::string property;
        std::shared_ptr<com::ListState> state;
        com::CollectionObject* collection = nullptr;
    };

    [[nodiscard]] std::shared_ptr<com::ListState> selectable_state() const {
        for (const Held& held : held_) {
            if (held.state->spec->selectable) {
                return held.state;
            }
        }
        return nullptr;
    }

    [[nodiscard]] std::shared_ptr<com::ListState> state_of_kind(
        const char* name) const {
        for (const Held& held : held_) {
            if (std::string(held.state->spec->name) == name) {
                return held.state;
            }
        }
        return nullptr;
    }

    static HRESULT text_result(const std::string& text, VARIANT* result) {
        const std::wstring wide(text.begin(), text.end());
        result->vt = VT_BSTR;
        result->bstrVal = SysAllocString(wide.c_str());
        return S_OK;
    }

    static void store_range(com::ListState& combo, const TextRange range) {
        combo.sel_start = static_cast<double>(range.start);
        combo.sel_length = static_cast<double>(range.length);
    }

    // ShowTips, and HotTracking of a TabStrip, are set at design time.
    bool read_only(const std::string& member) {
        if (member == "showtips") {
            return state_of_kind("Tab") != nullptr ||
                   state_of_kind("Button") != nullptr ||
                   state_of_kind("Panel") != nullptr;
        }
        return member == "hottracking" && state_of_kind("Tab") != nullptr;
    }

    // Text, SelStart, SelLength and SelText of an ImageCombo (images.hpp).
    static HRESULT put_combo(com::ListState& combo, const std::string& member,
                             const VARIANT& value,
                             std::vector<std::string>* events) {
        if (member == "selstart" || member == "sellength") {
            long number = 0;
            if (com::detail::to_long(value, &number)) {
                const auto range = selected_range(
                    combo.text.size(), combo.sel_start, combo.sel_length);
                store_range(combo,
                            member == "selstart"
                                ? move_start(range, number)
                                : set_length(range, number, combo.text.size()));
            }
            return S_OK;
        }
        if (member != "text" && member != "seltext") {
            return S_FALSE;
        }
        VARIANT converted;
        if (!com::detail::coerce('s', value, &converted)) {
            return S_FALSE;
        }
        const std::string wanted = com::detail::narrow(converted.bstrVal);
        VariantClear(&converted);
        if (member == "seltext") {
            const auto range = selected_range(
                combo.text.size(), combo.sel_start, combo.sel_length);
            combo.text = replace_selected(combo.text, combo.sel_start,
                                          combo.sel_length, wanted);
            store_range(combo, {range.start + wanted.size(), 0});
            events->push_back("Change");
            return S_OK;
        }
        const bool changed = combo.text != wanted;
        combo.text = wanted;
        store_range(combo, {});
        // The selection follows the text when an item has exactly that text.
        std::vector<std::string> texts;
        for (const auto& item : combo.items) {
            texts.push_back(com::detail::text_of(*item, "text"));
        }
        const auto match = item_with_text(texts, wanted);
        combo.selected = match.has_value() ? combo.items[*match] : nullptr;
        if (changed) {
            events->push_back("Change");
        }
        return S_OK;
    }

    // An ImageList given to a control: its images can then only grow. The
    // list is found through its own ListImages property.
    static void bind_image_list(const VARIANT& value) {
        VARIANT plain;
        VariantInit(&plain);
        if (VariantCopyInd(&plain, &value) != S_OK) {
            return;
        }
        if (plain.vt == VT_DISPATCH && plain.pdispVal != nullptr) {
            OLECHAR name[] = L"ListImages";
            OLECHAR* names[1] = {name};
            DISPID id = 0;
            DISPPARAMS none = {nullptr, nullptr, 0, 0};
            VARIANT images;
            VariantInit(&images);
            if (plain.pdispVal->GetIDsOfNames(IID_NULL, names, 1, 0, &id) ==
                    S_OK &&
                plain.pdispVal->Invoke(id, IID_NULL, 0, DISPATCH_PROPERTYGET,
                                       &none, &images, nullptr,
                                       nullptr) == S_OK &&
                images.vt == VT_DISPATCH && images.pdispVal != nullptr) {
                com::CollectionObject* collection = nullptr;
                if (images.pdispVal->QueryInterface(
                        com::detail::kCollectionIid,
                        reinterpret_cast<void**>(&collection)) == S_OK) {
                    collection->state()->bound = true;
                    collection->Release();
                }
            }
            VariantClear(&images);
        }
        VariantClear(&plain);
    }

    std::vector<Held> held_;
};

// Layout options on collection controls are Long-valued COM enumerations.
class CollectionLayoutBehaviour final : public CollectionBehaviour {
public:
    struct LayoutOption {
        const char* name;
        long maximum;
        long value = 0;
    };

    CollectionLayoutBehaviour(const std::vector<Entry>& collections,
                              std::vector<LayoutOption> options)
        : CollectionBehaviour(collections), options_(std::move(options)) {}

    HRESULT get(const std::string& member, const Index& index, VARIANT* result,
                long* error) override {
        const auto* option = layout_option(member);
        if (option == nullptr) {
            return CollectionBehaviour::get(member, index, result, error);
        }
        result->vt = VT_I4;
        result->lVal = option->value;
        return S_OK;
    }

    HRESULT put(const std::string& member, const Index& index,
                const VARIANT& value, long* error,
                std::vector<std::string>* events) override {
        auto* option = layout_option(member);
        if (option == nullptr) {
            return CollectionBehaviour::put(member, index, value, error,
                                            events);
        }
        VARIANT number;
        VariantInit(&number);
        const HRESULT converted = VariantChangeType(&number, &value, 0, VT_I4);
        if (converted != S_OK) {
            *error = converted == DISP_E_OVERFLOW ? 6 : 13;
            return E_FAIL;
        }
        if (number.lVal < 0 || number.lVal > option->maximum) {
            *error = 380;
            return E_FAIL;
        }
        option->value = number.lVal;
        record_flag(member, number);
        return S_OK;
    }

private:
    LayoutOption* layout_option(const std::string& member) {
        for (auto& option : options_) {
            if (member == option.name) {
                return &option;
            }
        }
        return nullptr;
    }

    std::vector<LayoutOption> options_;
};

// The behaviour of the class called `class_name`, none for most of them yet.
inline std::unique_ptr<wfc::com::Behaviour> make_behaviour(
    const char* class_name) {
    using Entry = CollectionBehaviour::Entry;
    using Layout = CollectionLayoutBehaviour::LayoutOption;
    if (_stricmp(class_name, "TabStrip") == 0) {
        return std::make_unique<CollectionLayoutBehaviour>(
            std::vector<Entry>{{"tabs", &com::tab_spec()}},
            std::vector<Layout>{{"style", 2},
                                {"tabwidthstyle", 2},
                                {"placement", 3},
                                {"tabstyle", 1}});
    }
    if (_stricmp(class_name, "StatusBar") == 0) {
        return std::make_unique<CollectionBehaviour>(
            std::vector<Entry>{{"panels", &com::panel_spec()}});
    }
    if (_stricmp(class_name, "Toolbar") == 0) {
        return std::make_unique<CollectionBehaviour>(
            std::vector<Entry>{{"buttons", &com::button_spec()}});
    }
    if (_stricmp(class_name, "TreeView") == 0) {
        return std::make_unique<CollectionLayoutBehaviour>(
            std::vector<Entry>{{"nodes", &com::node_spec()}},
            std::vector<Layout>{
                {"style", 7, 7}, {"linestyle", 1}, {"labeledit", 1}});
    }
    if (_stricmp(class_name, "ListView") == 0) {
        return std::make_unique<CollectionLayoutBehaviour>(
            std::vector<Entry>{{"listitems", &com::list_item_spec()},
                               {"columnheaders", &com::column_spec()}},
            std::vector<Layout>{{"view", 3},
                                {"arrange", 2},
                                {"appearance", 1, 1},
                                {"borderstyle", 1, 1},
                                {"labeledit", 1}});
    }
    if (_stricmp(class_name, "ImageList") == 0) {
        return std::make_unique<CollectionBehaviour>(
            std::vector<Entry>{{"listimages", &com::list_image_spec()}});
    }
    if (_stricmp(class_name, "ImageCombo") == 0) {
        return std::make_unique<CollectionBehaviour>(
            std::vector<Entry>{{"comboitems", &com::combo_item_spec()}});
    }
    if (_stricmp(class_name, "ProgressBar") == 0) {
        return std::make_unique<RangeBehaviour>(0.0, 100.0, false);
    }
    if (_stricmp(class_name, "Slider") == 0) {
        return std::make_unique<RangeBehaviour>(0.0, 10.0, true);
    }
    return nullptr;
}

}  // namespace wfc::mscomctl

#endif  // WFC_MSCOMCTL_COM_BEHAVIOUR_HPP
