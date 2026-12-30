# nab2D

A small C++23 library for 2D games, built on SDL3. It covers drawing
(textures, text, sprites, shapes), a list of objects to update and draw each
frame, keyboard and mouse bindings, and circle/box collisions.

You still create the window and renderer and write the main loop yourself with
plain SDL.

## Requirements

- CMake 3.30 or newer
- A compiler with C++23 support (tested with Clang on Linux)
- FreeType and HarfBuzz, used by SDL_ttf. On Fedora:
  `dnf install freetype-devel harfbuzz-devel`
- On Linux, the development packages SDL needs for your desktop, see
  [SDL's list](https://github.com/libsdl-org/SDL/blob/main/docs/README-linux.md)

SDL, SDL_image and SDL_ttf are submodules of this repo and are built with it, so
you don't need to install them.

## Adding it to your project

```sh
git submodule add git@github.com:nabielkandiel/nab2Dlib.git vendored/nab2Dlib
git -C vendored/nab2Dlib submodule update --init
```

The SDL and SDL_image submodules use SSH URLs, so you need an SSH key set up on
GitHub.

Then in your `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.30)
project(my_game LANGUAGES CXX)

# put the program and the SDL libraries in the same folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_subdirectory(vendored/nab2Dlib)

add_executable(my_game main.cpp)
target_link_libraries(my_game PRIVATE nab2D)
```

Linking `nab2D` also gives you SDL3 and SDL3_ttf. If you call SDL_image
yourself, link `SDL3_image::SDL3_image` too.

If your project already adds its own SDL, do that before
`add_subdirectory(vendored/nab2Dlib)` and the library uses yours.

## Example

A ball you move with A and D, and a wall that stops it. Escape quits.

```cpp
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "nab2D/collision_manager.hpp"
#include "nab2D/entity_manager.hpp"
#include "nab2D/input_manager_base.hpp"
#include "nab2D/shapes.hpp"

// Your own input states. GLOBAL is required.
enum class InputState : uint8_t
{
    GLOBAL,
    PLAYING,
};
using InputManager = InputManagerBase<InputState>;

class Ball : public ObjectBase, public CollidableBase
{
  public:
    Ball(EntityManager &entities, CollisionManager &collisions,
         InputManager &input_manager)
        : ObjectBase(entities), CollidableBase(collisions),
          input(input_manager)
    {
        input.bindHeldKey(this, SDL_SCANCODE_A, InputState::PLAYING,
                          [this](float delta_t) { pos.x -= SPEED * delta_t; });
        input.bindHeldKey(this, SDL_SCANCODE_D, InputState::PLAYING,
                          [this](float delta_t) { pos.x += SPEED * delta_t; });
    }
    ~Ball() override
    {
        input.unbindAll(this);
    }

    void update(float /*delta_t*/) override {}
    void render(SDL_Renderer *renderer) override
    {
        fillRoundedRect(renderer,
                        {.x = pos.x - RADIUS,
                         .y = pos.y - RADIUS,
                         .w = RADIUS * 2.F,
                         .h = RADIUS * 2.F},
                        RADIUS, {.r = 200, .g = 40, .b = 40, .a = 255});
    }

    [[nodiscard]] Collider getCollider() const override
    {
        return {.type = ShapeType::CIRCLE,
                .circle = {.center_pos = pos, .radius = RADIUS}};
    }
    [[nodiscard]] float getInverseMass() const override
    {
        return 1.F;
    }
    void translate(SDL_FPoint delta) override
    {
        pos.x += delta.x;
        pos.y += delta.y;
    }

  private:
    static constexpr float SPEED = 300.F; // pixels per second
    static constexpr float RADIUS = 20.F;

    InputManager &input;
    SDL_FPoint pos{.x = 320.F, .y = 240.F};
};

class Wall : public ObjectBase, public CollidableBase
{
  public:
    Wall(EntityManager &entities, CollisionManager &collisions)
        : ObjectBase(entities), CollidableBase(collisions)
    {
    }

    void update(float /*delta_t*/) override {}
    void render(SDL_Renderer *renderer) override
    {
        fillRoundedRect(renderer, {.x = 480.F, .y = 140.F, .w = 40.F, .h = 200.F},
                        4.F, {.r = 60, .g = 60, .b = 60, .a = 255});
    }

    // a box is described by its center and half of its size
    [[nodiscard]] Collider getCollider() const override
    {
        return {.type = ShapeType::AABB,
                .aabb = {.center_pos = {.x = 500.F, .y = 240.F},
                         .half = {.x = 20.F, .y = 100.F}}};
    }
    // 0 means it can't be pushed
    [[nodiscard]] float getInverseMass() const override
    {
        return 0.F;
    }
    void translate(SDL_FPoint /*delta*/) override {}
};

int main(int /*argc*/, char * /*argv*/[])
{
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("nab2D", 640, 480, 0, &window,
                                     &renderer)) {
        SDL_Log("SDL error: %s", SDL_GetError());
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);

    { // everything in here is destroyed before SDL shuts down
        EntityManager entities;
        CollisionManager collisions;
        InputManager input(InputState::PLAYING);

        Ball ball(entities, collisions, input);
        Wall wall(entities, collisions);

        bool quit = false;
        input.bindKeyDown(&quit, SDLK_ESCAPE, InputState::GLOBAL,
                          [&quit]() { quit = true; });

        uint64_t last = SDL_GetTicksNS();
        while (!quit) {
            const uint64_t now = SDL_GetTicksNS();
            const float delta_t = static_cast<float>(now - last) / 1e9F;
            last = now;

            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    quit = true;
                } else {
                    input.handleEvent(event);
                }
            }

            input.update(delta_t);           // held keys
            entities.updateEntites(delta_t); // update() on every object
            collisions.step();               // push overlapping objects apart

            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderClear(renderer);
            entities.renderEntities(renderer); // render() on every object
            SDL_RenderPresent(renderer);
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
```

## What's in it

| Header | Contents |
| --- | --- |
| `nab2D/texture.hpp` | `Texture`: an image or rendered text you can draw |
| `nab2D/font.hpp` | `Font`: a font file opened at one size |
| `nab2D/text.hpp` | `Text`: a string that is only re-rendered when it changes |
| `nab2D/sprites.hpp` | `Sprites`: one image cut into frames, picked with an enum |
| `nab2D/shapes.hpp` | `fillRoundedRect` |
| `nab2D/object_base.hpp` | `ObjectBase`: base class for anything updated and drawn each frame |
| `nab2D/entity_manager.hpp` | `EntityManager`: updates and draws all living objects |
| `nab2D/input_manager_base.hpp` | `InputManagerBase`: key and mouse callbacks |
| `nab2D/collidable_base.hpp` | `CollidableBase`: base class for anything that can collide |
| `nab2D/collision_manager.hpp` | `CollisionManager`: finds and resolves collisions |

### Images

```cpp
Texture image;
image.setColorKey({.r = 0, .g = 180, .b = 180, .a = 0}); // optional, before loading
if (!image.loadFromFile("assets/ball.png", renderer)) {
    // the reason has already been logged
}

// draw at (10, 20) in its original size
image.render({.x = 10.F, .y = 20.F}, renderer, nullptr, nullptr);
```

The last two arguments are the part of the image to draw and the size to draw it
at. `renderWithTransform` can also rotate and flip.

### Text

Call `TTF_Init()` before opening a font.

```cpp
Font font("assets/font.ttf", 24.F);
if (!font.isValid()) {
    SDL_Log("Could not open font: %s", SDL_GetError());
}

Text score(font, {.r = 0, .g = 0, .b = 0, .a = 255});
score.setText("Score: 0");
score.renderText({.x = 10.F, .y = 10.F}, renderer);
```

### Sprites

The enum needs a `COUNT` value at the end. The array says which frame of the
image each value is, left to right and then top to bottom.

```cpp
enum class Direction : uint8_t { UP, DOWN, LEFT, RIGHT, COUNT };

Sprites<Direction> sprite(image, {Direction::LEFT, Direction::UP,
                                  Direction::DOWN, Direction::RIGHT});
sprite.sliceTextureBox(32.F, 32.F, {.rows = 2, .cols = 2});
sprite.setActiveDir(Direction::UP);
sprite.renderActive(renderer, {.x = 100.F, .y = 100.F}); // centered here
```

Use `sliceTextureHorizontal` if all frames are in one row. Always call
`setActiveDir` before drawing, there is no default frame.

### Objects

Derive from `ObjectBase` and implement `update` and `render`. An object adds
itself to the `EntityManager` when it is created and removes itself when it is
destroyed.

If all your objects need something else as well, put it in your own class in
between and derive from that:

```cpp
class GameObject : public ObjectBase
{
  public:
    GameObject(EntityManager &entities, InputManager &input_manager)
        : ObjectBase(entities), input(&input_manager)
    {
    }

  protected:
    InputManager *input;
};
```

Objects are drawn in no particular order. If something has to be on top, draw it
yourself after `renderEntities`.

### Input

| Function | Runs the callback |
| --- | --- |
| `bindKeyDown` | once when a key is pressed |
| `bindHeldKey` | every `update` while the key is held, with the frame time |
| `bindMouseEvent` | for an SDL mouse event type, e.g. `SDL_EVENT_MOUSE_BUTTON_DOWN` |

Every binding belongs to an input state and only runs while that state is
active. Switch with `setInputState`, for example when the game is paused.
Bindings with the `GLOBAL` state always run.

The first argument is the owner of the binding. Call `unbindAll(this)` in your
destructor, otherwise the callback can run on an object that is gone. Don't bind
or unbind from inside a callback.

### Collisions

Derive from `CollidableBase`. You have to implement:

- `getCollider`: a circle or a box that isn't rotated
- `translate`: move by this much, called to separate overlapping objects
- `getInverseMass`: 1 / mass, or 0 for something that can't be pushed

Optional:

- `getVelocity` and `setVelocity`: needed if objects should bounce
- `getRestitution`: how bouncy, from 0 to 1 (the default)
- `getLayerMask`: two objects only collide if their masks share a bit. By default
  everything collides.

Call `step()` once per frame, after moving your objects.

## Lifetimes

Destroy things in this order:

1. your objects
2. the managers, textures, and fonts they use
3. the SDL renderer and window
4. `TTF_Quit()` and `SDL_Quit()`

## License

GPLv3, see [LICENSE](LICENSE).
