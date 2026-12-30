#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_scancode.h>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <utility>
#include <vector>

// Runs callbacks for keyboard and mouse input. StateType is your own enum of
// input states, a binding only fires while its state is the active one. The
// enum needs a GLOBAL value, bindings with that state always fire.
template <typename StateType> class InputManagerBase
{
  public:
    explicit InputManagerBase(StateType initial_state)
        : input_state(initial_state)
    {
    }

    using ActionCallback = std::function<void()>;
    using ContinuousCallback = std::function<void(float delata_t)>;

    // the callbacks are moved, clang-tidy just can't see that in a template
    // NOLINTBEGIN(performance-unnecessary-value-param)
    void bindKeyDown(const void *owner, SDL_Keycode key, StateType state,
                     ActionCallback callback)
    {
        keyDownBindings[key].push_back(
            {.owner = owner, .callback = std::move(callback), .state = state});
    }

    void bindHeldKey(const void *owner, SDL_Scancode scanCode, StateType state,
                     ContinuousCallback callback)
    {
        heldKeyBindings[scanCode].push_back(
            {.owner = owner, .callback = std::move(callback), .state = state});
    }

    void bindMouseEvent(const void *owner, uint32_t eventType, StateType state,
                        ActionCallback callback)
    {
        mouseBinding[eventType].push_back(
            {.owner = owner, .callback = std::move(callback), .state = state});
    }
    // NOLINTEND(performance-unnecessary-value-param)

    void setInputState(StateType state)
    {
        input_state = state;
    }

    void handleEvent(const SDL_Event &event)
    {
        if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            auto itter = keyDownBindings.find(event.key.key);
            if (itter != keyDownBindings.end()) {
                for (const auto &binding : itter->second) {
                    if (binding.state == StateType::GLOBAL ||
                        input_state == binding.state) {
                        binding.callback();
                    }
                }
            }
        } else {
            auto itter = mouseBinding.find(event.type);
            if (itter != mouseBinding.end()) {
                for (const auto &binding : itter->second) {
                    if (binding.state == StateType::GLOBAL ||
                        input_state == binding.state) {
                        binding.callback();
                    }
                }
            }
        }
    }

    void update(float delta_t)
    {
        const bool *key_states = SDL_GetKeyboardState(nullptr);
        for (const auto &[scancode, callbacks] : heldKeyBindings) {
            if (key_states[scancode]) {
                for (const auto &binding : callbacks) {
                    if (binding.state == StateType::GLOBAL ||
                        input_state == binding.state) {
                        binding.callback(delta_t);
                    }
                }
            }
        }
    }

    void unbindAll(const void *owner)
    {
        auto remove_owner = [owner](auto &map) {
            for (auto &[key, list] : map) {
                std::erase_if(list, [owner](const auto &bind) {
                    return bind.owner == owner;
                });
            }
        };

        remove_owner(keyDownBindings);
        remove_owner(mouseBinding);
        remove_owner(heldKeyBindings);
    }

  private:
    template <typename CB> struct Binding
    {
        const void *owner;
        CB callback;
        StateType state;
    };

    StateType input_state;

    std::unordered_map<SDL_Keycode, std::vector<Binding<ActionCallback>>>
        keyDownBindings;
    //                 //event type
    std::unordered_map<uint32_t, std::vector<Binding<ActionCallback>>>
        mouseBinding;
    std::unordered_map<SDL_Scancode, std::vector<Binding<ContinuousCallback>>>
        heldKeyBindings;
};
