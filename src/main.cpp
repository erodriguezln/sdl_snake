#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <vector>
#include <random>
#include <set>

SDL_Window *window;
SDL_Renderer *renderer;

// TODO: temp just testing, after i should use appstate
float speed = 300;
float xDirection = -1.0;
float yDirection = 0;
float lastXDirection = -1.0;
float lastYDirection = 0;
int SCREEN_WIDTH = 800;
int SCREEN_HEIGHT = 800;

Uint64 lastTime;
double deltaTime;

float currentDistance = 0.0;

int cellSize = 50;
int CellsInARow = SCREEN_WIDTH / cellSize;

std::set<std::pair<int, int> > freeCells;


SDL_FRect gridTile = {
    0,
    0,
    static_cast<float>(cellSize),
    static_cast<float>(cellSize)
};

// temp
SDL_FRect rectangle = {
    static_cast<float>(SCREEN_WIDTH) / 2,
    static_cast<float>(SCREEN_HEIGHT) / 2,
    static_cast<float>(cellSize),
    static_cast<float>(cellSize)
};
std::vector<SDL_FRect> body = {rectangle};

SDL_FRect fruit = {
    500,
    200,
    static_cast<float>(cellSize),
    static_cast<float>(cellSize)
};

std::set<std::pair<int, int> >::iterator cellIterator;


SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("Snakeeeeeeeeeeeeeee", SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    // Seed the random number generator
    srand(static_cast<unsigned int>(SDL_GetTicks()));

    for (size_t i = 0; i < CellsInARow; i++) {
        for (size_t j = 0; j < CellsInARow; j++) {
            freeCells.insert({static_cast<int>(i * cellSize), static_cast<int>(j * cellSize)});
        }
    }

    // Erase the initial snake head position so the fruit doesn't spawn on it
    freeCells.erase({static_cast<int>(rectangle.x), static_cast<int>(rectangle.y)});

    cellIterator = freeCells.begin();
    std::advance(cellIterator, rand() % freeCells.size());
    auto [fx, fy] = *cellIterator;

    fruit.x = fx;
    fruit.y = fy;


    lastTime = SDL_GetTicks();
    deltaTime = 0.0;

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0,SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);

    Uint64 currentTime = SDL_GetTicks();
    deltaTime = (currentTime - lastTime) / 1000.0;
    lastTime = currentTime;

    currentDistance += deltaTime * speed;

    // gridTile.x = 0;
    // gridTile.y = 0;
    //
    // for (size_t i = 0; i < 8; i++) {
    //     gridTile.y = cellSize * i;
    //     for (size_t j = 0; j < 8; j++) {
    //         gridTile.x = j * cellSize;
    //         SDL_SetRenderDrawColor(renderer, 255, 0, 0,SDL_ALPHA_OPAQUE);
    //         SDL_RenderRect(renderer, &gridTile);
    //     }
    // }

    if (currentDistance >= cellSize) {
        // Update last movement direction to prevent double-press bug
        lastXDirection = xDirection;
        lastYDirection = yDirection;

        SDL_FRect lastPosition = body[0];
        SDL_FRect nextPosition = body[0];
        nextPosition.x += cellSize * xDirection;
        nextPosition.y += cellSize * yDirection;

        bool willEatFruit = (static_cast<int>(nextPosition.x) == static_cast<int>(fruit.x) && 
                             static_cast<int>(nextPosition.y) == static_cast<int>(fruit.y));

        body[0] = nextPosition;

        if (willEatFruit) {
            // only the space occupied by the head is freed, not the tail, as it grows
            freeCells.erase({static_cast<int>(body[0].x), static_cast<int>(body[0].y)});

            if (freeCells.empty()) {
                SDL_Log("You win!");
                return SDL_APP_SUCCESS;
            }

            cellIterator = freeCells.begin();
            std::advance(cellIterator, rand() % freeCells.size());
            auto [fx, fy] = *cellIterator;

            fruit.x = fx;
            fruit.y = fy;

            SDL_Log("Fruit at: %f, %f", fruit.x, fruit.y);

            // Append a new segment, the movement loop below will position it correctly
            body.push_back(body.back());
        } else {
            freeCells.erase({static_cast<int>(body[0].x), static_cast<int>(body[0].y)});
            freeCells.insert({static_cast<int>(body.back().x), static_cast<int>(body.back().y)});
        }


        for (size_t i = 1; i < body.size(); ++i) {
            SDL_FRect &element = body[i];

            SDL_FRect lastChildPosition = element;

            element.x = lastPosition.x;
            element.y = lastPosition.y;

            lastPosition = lastChildPosition;
        }
        currentDistance -= cellSize;
    }

    // Render snake body
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    for (const SDL_FRect &element : body) {
        SDL_RenderFillRect(renderer, &element);
    }

    // Render fruit
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderFillRect(renderer, &fruit);

    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }

    if (event->type == SDL_EVENT_KEY_DOWN) {
        float newX = xDirection;
        float newY = yDirection;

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

        bool isOpposite = (newX == -lastXDirection && newY == -lastYDirection);

        if (body.size() == 1 || !isOpposite) {
            xDirection = newX;
            yDirection = newY;
        }


    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    SDL_Log("Quit");
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
