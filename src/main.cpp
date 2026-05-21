#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <vector>
#include <random>
#include <set>

struct AppState {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    float speed = 300.0f;
    float xDirection = -1.0f;
    float yDirection = 0.0f;
    float lastXDirection = -1.0f;
    float lastYDirection = 0.0f;

    const int SCREEN_WIDTH = 800;
    const int SCREEN_HEIGHT = 800;
    const int cellSize = 50;
    const int CellsInARow = SCREEN_WIDTH / cellSize;

    Uint64 lastTime = 0;
    double deltaTime = 0.0;

    float currentDistance = 0.0f;

    std::set<std::pair<int, int>> freeCells;

    SDL_FRect gridTile;
    SDL_FRect rectangle;
    std::vector<SDL_FRect> body;
    SDL_FRect fruit;

    std::set<std::pair<int, int>>::iterator cellIterator;

    AppState() {
        gridTile = {
            0.0f,
            0.0f,
            static_cast<float>(cellSize),
            static_cast<float>(cellSize)
        };

        rectangle = {
            static_cast<float>(SCREEN_WIDTH) / 2.0f,
            static_cast<float>(SCREEN_HEIGHT) / 2.0f,
            static_cast<float>(cellSize),
            static_cast<float>(cellSize)
        };

        body = { rectangle };

        fruit = {
            500.0f,
            200.0f,
            static_cast<float>(cellSize),
            static_cast<float>(cellSize)
        };
    }
};

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
    AppState *state = new AppState();
    *appstate = state;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        delete state;
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("Snakeeeeeeeeeeeeeee", state->SCREEN_WIDTH, state->SCREEN_HEIGHT, 0, &state->window, &state->renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        delete state;
        return SDL_APP_FAILURE;
    }

    // Seed the random number generator
    srand(static_cast<unsigned int>(SDL_GetTicks()));

    for (size_t i = 0; i < state->CellsInARow; i++) {
        for (size_t j = 0; j < state->CellsInARow; j++) {
            state->freeCells.insert({static_cast<int>(i * state->cellSize), static_cast<int>(j * state->cellSize)});
        }
    }

    // Erase the initial snake head position so the fruit doesn't spawn on it
    state->freeCells.erase({static_cast<int>(state->rectangle.x), static_cast<int>(state->rectangle.y)});

    state->cellIterator = state->freeCells.begin();
    std::advance(state->cellIterator, rand() % state->freeCells.size());
    auto [fx, fy] = *state->cellIterator;

    state->fruit.x = fx;
    state->fruit.y = fy;

    state->lastTime = SDL_GetTicks();
    state->deltaTime = 0.0;

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    AppState *state = static_cast<AppState*>(appstate);
    if (!state) return SDL_APP_FAILURE;

    SDL_SetRenderDrawColor(state->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(state->renderer);

    Uint64 currentTime = SDL_GetTicks();
    state->deltaTime = (currentTime - state->lastTime) / 1000.0;
    state->lastTime = currentTime;

    state->currentDistance += state->deltaTime * state->speed;

    if (state->currentDistance >= state->cellSize) {
        // Update last movement direction to prevent double-press bug
        state->lastXDirection = state->xDirection;
        state->lastYDirection = state->yDirection;

        SDL_FRect lastPosition = state->body[0];
        SDL_FRect nextPosition = state->body[0];
        nextPosition.x += state->cellSize * state->xDirection;
        nextPosition.y += state->cellSize * state->yDirection;

        bool willEatFruit = (static_cast<int>(nextPosition.x) == static_cast<int>(state->fruit.x) && 
                             static_cast<int>(nextPosition.y) == static_cast<int>(state->fruit.y));

        state->body[0] = nextPosition;

        if (willEatFruit) {
            // only the space occupied by the head is freed, not the tail, as it grows
            state->freeCells.erase({static_cast<int>(state->body[0].x), static_cast<int>(state->body[0].y)});

            if (state->freeCells.empty()) {
                SDL_Log("You win!");
                return SDL_APP_SUCCESS;
            }

            state->cellIterator = state->freeCells.begin();
            std::advance(state->cellIterator, rand() % state->freeCells.size());
            auto [fx, fy] = *state->cellIterator;

            state->fruit.x = fx;
            state->fruit.y = fy;

            SDL_Log("Fruit at: %f, %f", state->fruit.x, state->fruit.y);

            // Append a new segment, the movement loop below will position it correctly
            state->body.push_back(state->body.back());
        } else {
            state->freeCells.erase({static_cast<int>(state->body[0].x), static_cast<int>(state->body[0].y)});
            state->freeCells.insert({static_cast<int>(state->body.back().x), static_cast<int>(state->body.back().y)});
        }

        for (size_t i = 1; i < state->body.size(); ++i) {
            SDL_FRect &element = state->body[i];

            SDL_FRect lastChildPosition = element;

            element.x = lastPosition.x;
            element.y = lastPosition.y;

            lastPosition = lastChildPosition;
        }
        state->currentDistance -= state->cellSize;
    }

    // Render snake body
    SDL_SetRenderDrawColor(state->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    for (const SDL_FRect &element : state->body) {
        SDL_RenderFillRect(state->renderer, &element);
    }

    // Render fruit
    SDL_SetRenderDrawColor(state->renderer, 0, 255, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderFillRect(state->renderer, &state->fruit);

    SDL_RenderPresent(state->renderer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    AppState *state = static_cast<AppState*>(appstate);
    if (!state) return SDL_APP_FAILURE;

    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }

    if (event->type == SDL_EVENT_KEY_DOWN) {
        float newX = state->xDirection;
        float newY = state->yDirection;

        switch (event->key.scancode) {
            case SDL_SCANCODE_ESCAPE:
                return SDL_APP_SUCCESS;
            case SDL_SCANCODE_W:
                newY = -1;
                newX = 0;
                break;
            case SDL_SCANCODE_S:
                newY = 1;
                newX = 0;
                break;
            case SDL_SCANCODE_A:
                newY = 0;
                newX = -1;
                break;
            case SDL_SCANCODE_D:
                newY = 0;
                newX = 1;
                break;
            default:
                break;
        }

        bool isOpposite = (newX == -state->lastXDirection && newY == -state->lastYDirection);

        if (state->body.size() == 1 || !isOpposite) {
            state->xDirection = newX;
            state->yDirection = newY;
        }
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    AppState *state = static_cast<AppState*>(appstate);
    SDL_Log("Quit");
    if (state) {
        SDL_DestroyRenderer(state->renderer);
        SDL_DestroyWindow(state->window);
        delete state;
    }
    SDL_Quit();
}
