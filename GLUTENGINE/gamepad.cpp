// Controller support (SDL2). updateGamepad() is called once per game tick.
// Any controller SDL knows works, and it can be plugged in or out mid-game.
#include <SDL.h> // the system SDL2, not the old bundled headers
#include <cmath>
#include "cGameManager.h"

extern GameManager GM;
void processNormalKeys(unsigned char key, int xx, int yy);
void holdGun(int source, int gun, bool down);

namespace
{
	enum { PAGE_MAIN = 0, PAGE_PLAY = 1, PAGE_PAUSE = 4, PAGE_CONTROLS = 5, PAGE_OVER = 7, PAGE_LEVEL = 8 };
	const float DEADZONE = 0.2f;
	const int GAME_OVER_WAIT = 45; // ticks, so firing as you die doesn't skip the screen

	SDL_GameController *pad = NULL;
	bool wasA, wasB, wasStart, wasUp, wasDown, wasLeft, wasRight;
	int lastPage = -1, ticksOnPage = 0;

	void start()
	{
		// SDL has no window here, so it must be told to listen without one,
		// and to leave Ctrl+C alone.
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
		SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
		if (SDL_Init(SDL_INIT_GAMECONTROLLER) != 0)
			cerr << "Controller support is off: " << SDL_GetError() << endl;
	}

	void findPad()
	{
		if (pad && !SDL_GameControllerGetAttached(pad))
		{
			SDL_GameControllerClose(pad);
			pad = NULL;
			cout << "\nCONTROLLER DISCONNECTED" << endl;
			if (GM.getPage() == PAGE_PLAY)
				processNormalKeys(27, 0, 0); // pause
		}
		for (int i = 0; !pad && i < SDL_NumJoysticks(); i++)
		{
			if (!SDL_IsGameController(i)) continue;
			pad = SDL_GameControllerOpen(i);
			if (pad) cout << "\nCONTROLLER: " << SDL_GameControllerName(pad) << endl;
		}
	}

	bool button(SDL_GameControllerButton b) { return SDL_GameControllerGetButton(pad, b) != 0; }

	float axis(SDL_GameControllerAxis a)
	{
		float v = SDL_GameControllerGetAxis(pad, a) / 32767.0f;
		return v < -1 ? -1 : v;
	}

	// True only on the tick a button goes down.
	bool pressed(bool now, bool &before)
	{
		bool hit = now && !before;
		before = now;
		return hit;
	}
}

void updateGamepad()
{
	static bool started = false;
	if (!started) { start(); started = true; }

	SDL_Event e;
	while (SDL_PollEvent(&e)) {}
	findPad();
	if (!pad)
	{
		for (int g = 0; g < GUN_COUNT; g++) holdGun(1, g, false);
		return;
	}

	float x = axis(SDL_CONTROLLER_AXIS_LEFTX), y = -axis(SDL_CONTROLLER_AXIS_LEFTY);
	float size = sqrt(x * x + y * y);
	if (size < DEADZONE) x = y = 0;
	else
	{
		float scale = (min(size, 1.0f) - DEADZONE) / (1 - DEADZONE) / size;
		x *= scale;
		y *= scale;
	}
	if (button(SDL_CONTROLLER_BUTTON_DPAD_LEFT)) x = -1;
	if (button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) x = 1;
	if (button(SDL_CONTROLLER_BUTTON_DPAD_DOWN)) y = -1;
	if (button(SDL_CONTROLLER_BUTTON_DPAD_UP)) y = 1;

	bool a = pressed(button(SDL_CONTROLLER_BUTTON_A), wasA);
	bool b = pressed(button(SDL_CONTROLLER_BUTTON_B), wasB);
	bool menu = pressed(button(SDL_CONTROLLER_BUTTON_START), wasStart);
	bool up = pressed(y > 0.5f, wasUp);
	bool down = pressed(y < -0.5f, wasDown);
	bool left = pressed(x < -0.5f, wasLeft);
	bool right = pressed(x > 0.5f, wasRight);

	holdGun(1, MACHINE, wasA);
	holdGun(1, LASER, button(SDL_CONTROLLER_BUTTON_X));
	holdGun(1, SPREAD, button(SDL_CONTROLLER_BUTTON_Y));
	holdGun(1, HOMING, axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 0.4f);

	int page = GM.getPage();
	ticksOnPage = page == lastPage ? ticksOnPage + 1 : 0;
	lastPage = page;

	if (page == PAGE_PLAY)
	{
		if (x) GM.getShip().moveShipHorizontal(x);
		if (y) GM.getShip().moveShipVertical(y);
		if (b) GM.dropMine();
		if (menu) processNormalKeys(27, 0, 0);
		return;
	}
	if (page == PAGE_LEVEL)
	{
		if (left || up) GM.moveChoice(-1);
		if (right || down) GM.moveChoice(1);
		if (a) GM.takeChoice();
		return;
	}

	if (up) processNormalKeys('w', 0, 0);
	if (down) processNormalKeys('s', 0, 0);

	if (page == PAGE_PAUSE && (b || menu))
		GM.setPage(PAGE_PLAY); // carry on with the same round
	else if (page == PAGE_CONTROLS && b)
	{
		GM.Action(PAGE_PAUSE);
		GM.setPage(PAGE_PAUSE);
	}
	else if (a && !(page == PAGE_OVER && ticksOnPage < GAME_OVER_WAIT))
		processNormalKeys(' ', 0, 0);
}
