#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <vector>

SDL_Window *window;
SDL_Renderer *renderer;

// TODO: temp just testing, after i should use appstate
float speed = 300;
float xDirection = -1.0;
float yDirection = 0;
int SCREEN_WIDTH = 800;
int SCREEN_HEIGHT = 600;

Uint64 lastTime;
double deltaTime;

float currentDistance = 0.0;

int tileSize = 50;

// temp
SDL_FRect rectangle = {
    static_cast<float>(SCREEN_WIDTH) / 2 - static_cast<float>(tileSize) / 2,
    static_cast<float>(SCREEN_HEIGHT) / 2 - static_cast<float>(tileSize) /2,
    static_cast<float>(tileSize),
    static_cast<float>(tileSize)
};
std::vector<SDL_FRect> body = {rectangle};

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("SDL_Window", SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }


    lastTime = SDL_GetTicks();
    deltaTime = 0.0;

    // TODO: temp just testing
    body.push_back(body[0]);
    body[1].x += static_cast<float>(tileSize);
    body.push_back(body[1]);
    body[2].x += static_cast<float>(tileSize);
    // rectangle = {SCREEN_WIDTH/2, SCREEN_HEIGHT/2, 100.0, 100.0};

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0,SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer);

    Uint64 currentTime = SDL_GetTicks();
    deltaTime = (currentTime - lastTime) / 1000.0;
    lastTime = currentTime;

    currentDistance += deltaTime * speed;

    if (currentDistance >= tileSize) {
        SDL_FRect lastPosition = body[0];
        body[0].x += tileSize * xDirection;
        body[0].y += tileSize * yDirection;

        for (size_t i = 1; i < body.size(); ++i) {
            SDL_FRect& element = body[i];
            SDL_FRect lastChildPosition = element;

            element.x = lastPosition.x;
            element.y = lastPosition.y;

            lastPosition = lastChildPosition;
            SDL_SetRenderDrawColor(renderer, 255, 255, 255,SDL_ALPHA_OPAQUE);
            SDL_RenderRect(renderer, &element);
        }
        currentDistance -= tileSize;
    } else {
        for (SDL_FRect &element: body) {

            SDL_SetRenderDrawColor(renderer, 255, 255, 255,SDL_ALPHA_OPAQUE);
            SDL_RenderRect(renderer, &element);
        }
    }


    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }

    if (event->type == SDL_EVENT_KEY_DOWN) {
        switch (event->key.scancode) {
            case SDL_SCANCODE_ESCAPE:
                return SDL_APP_SUCCESS;
            case SDL_SCANCODE_W:
                yDirection = -1;
                xDirection = 0;
                break;
            case SDL_SCANCODE_S:
                yDirection = 1;
                xDirection = 0;
                break;
            case SDL_SCANCODE_A:
                yDirection = 0;
                xDirection = -1;
                break;
            case SDL_SCANCODE_D:
                yDirection = 0;
                xDirection = 1;
                break;
            default:
                break;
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
