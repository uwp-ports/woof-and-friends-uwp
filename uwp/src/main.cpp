#define SDL_MAIN_HANDLED
#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"

#include <wrl.h>

int bootstrap(int argc, char** argv)
{
  SDL_SetHint(SDL_HINT_ENABLE_SCREEN_KEYBOARD, "true");
  SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d12");

  return SDL_main(argc, argv);
}

int CALLBACK WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
  return SDL_RunApp(0, 0, bootstrap, NULL);
}
