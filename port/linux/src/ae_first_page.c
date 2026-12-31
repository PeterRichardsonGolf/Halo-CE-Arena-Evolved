/*
AE_FIRST_PAGE.C

A page of text before the game starts (ae_first_page.h). The game has no
files yet, so it is drawn with the menus' own faces (ae_font.h) as filled
rectangles on SDL's renderer: a run of pixels of one shade is one rectangle.
Those calls are the ones every desktop build has.
*/

#if defined(HALO_GAME_BROWSER) && !defined(HALO_ANDROID) && !defined(HALO_WEB) && !defined(HALO_SERVER)

#include "ae_first_page.h"
#include "ae_font.h"
#include "platform.h"
#include "halo_product.h"

#include <SDL3/SDL.h>
#include <string.h>

#define PROMPT "PRESS ANY BUTTON TO CLOSE"
/* (a button still held from starting the game does not close the page) */
#define DEAF_MS 700
#define SHADES 8

struct first_page_face
{
	int face;
	float em;
};

static const int background[3] = { 6, 12, 28 };
static const int white[3] = { 255, 255, 255 };
static const int body_color[3] = { 196, 210, 232 };
static const int ice[3] = { 132, 192, 255 };

static float face_measure(const char *piece, void *context)
{
	struct first_page_face const *face = context;

	return ae_font_measure(face->face, face->em, 0.0f, piece, NULL, NULL);
}

static void glyph_draw(SDL_Renderer *renderer, unsigned char const *bitmap, int width, int height, float x, float y,
	int const color[3])
{
	int row, column;

	for (row = 0; row < height; row++)
	{
		for (column = 0; column < width;)
		{
			int shade = (bitmap[row * width + column] * SHADES + 127) / 255, end = column + 1;
			SDL_FRect run;

			while (end < width && (bitmap[row * width + end] * SHADES + 127) / 255 == shade)
				end++;
			if (shade)
			{
				run.x = x + (float)column;
				run.y = y + (float)row;
				run.w = (float)(end - column);
				run.h = 1.0f;
				SDL_SetRenderDrawColor(renderer,
					(Uint8)(background[0] + (color[0] - background[0]) * shade / SHADES),
					(Uint8)(background[1] + (color[1] - background[1]) * shade / SHADES),
					(Uint8)(background[2] + (color[2] - background[2]) * shade / SHADES), 255);
				SDL_RenderFillRect(renderer, &run);
			}
			column = end;
		}
	}
}

static void line_draw(SDL_Renderer *renderer, struct first_page_face const *face, const char *text, int length, float x,
	float baseline, int const color[3])
{
	const char *cursor = text;
	unsigned int code, previous = 0;

	while (cursor < text + length && (code = ae_font_utf8_next(&cursor)) != 0)
	{
		int width, height, x_offset, y_offset;
		float advance = ae_font_advance(face->face, face->em, code, previous);
		unsigned char *bitmap = ae_font_glyph(face->face, face->em, code, &width, &height, &x_offset, &y_offset);

		if (bitmap)
		{
			glyph_draw(renderer, bitmap, width, height, (float)(int)(x + 0.5f) + (float)x_offset,
				(float)(int)(baseline + 0.5f) + (float)y_offset, color);
			ae_font_free(bitmap);
		}
		x += advance;
		previous = code;
	}
}

static void page_draw(SDL_Renderer *renderer, int width, int height, const char *title, const char *text)
{
	/* (sizes from the display's height; a very wide or a tall one keeps the same margins and a readable line) */
	float unit = (float)(height < width * 3 / 4 ? height : width * 3 / 4);
	float left = (float)width * 0.08f, column = (float)width * 0.84f, y;
	struct first_page_face heading = { AE_FACE_OPENCE, unit * 0.062f };
	struct first_page_face body = { AE_FACE_OVERPASS_750, unit * 0.034f };
	struct first_page_face prompt = { AE_FACE_OVERPASS_900, unit * 0.030f };
	SDL_FRect rule;

	if (column > body.em * 38.0f)
		column = body.em * 38.0f;
	SDL_SetRenderDrawColor(renderer, (Uint8)background[0], (Uint8)background[1], (Uint8)background[2], 255);
	SDL_RenderClear(renderer);
	y = (float)height * 0.16f;
	line_draw(renderer, &heading, title, (int)strlen(title), left, y, white);
	y += unit * 0.032f;
	rule.x = (float)(int)left;
	rule.y = (float)(int)y;
	rule.w = column;
	rule.h = unit * 0.003f < 1.0f ? 1.0f : (float)(int)(unit * 0.003f + 0.5f);
	SDL_SetRenderDrawColor(renderer, (Uint8)ice[0], (Uint8)ice[1], (Uint8)ice[2], 255);
	SDL_RenderFillRect(renderer, &rule);
	y += body.em * 2.0f;
	while (*text)
	{
		int length = ae_first_page_line(text, column, face_measure, &body);

		line_draw(renderer, &body, text, length, left, y, body_color);
		/* (an empty line is half a line's gap) */
		y += length ? body.em * 1.42f : body.em * 0.71f;
		text += length;
		if (*text == '\n' || *text == ' ')
			text++;
	}
	line_draw(renderer, &prompt, PROMPT, (int)strlen(PROMPT), left, (float)height * 0.92f, ice);
	SDL_RenderPresent(renderer);
}

int ae_first_page_show(const char *title, const char *text)
{
	const SDL_DisplayMode *mode;
	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Gamepad *pads[8] = { NULL };
	SDL_JoystickID *ids;
	Uint64 start, drawn = 0;
	int width = 1280, height = 800, count = 0, pad = 0, index, open = 1;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		platform_log("first page: no window: %s", SDL_GetError());
		return 0;
	}
	/* (with no pad to read, a key or a click still closes it) */
	SDL_Init(SDL_INIT_GAMEPAD);
	ae_font_embedded_load();
	mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
	if (mode)
	{
		width = mode->w;
		height = mode->h;
	}
	window = SDL_CreateWindow(HALO_PRODUCT_NAME, width, height, SDL_WINDOW_BORDERLESS);
	renderer = window ? SDL_CreateRenderer(window, NULL) : NULL;
	if (!renderer)
	{
		platform_log("first page: no window: %s", SDL_GetError());
		if (window)
			SDL_DestroyWindow(window);
		return 0;
	}
	ids = SDL_GetGamepads(&count);
	for (index = 0; ids && index < count && pad < (int)(sizeof(pads) / sizeof(pads[0])); index++)
	{
		if ((pads[pad] = SDL_OpenGamepad(ids[index])) != NULL)
			pad++;
	}
	SDL_free(ids);
	platform_log("first page: shown (%d x %d, %d pads): %s", width, height, pad, title);
	start = SDL_GetTicks();
	while (open)
	{
		SDL_Event event;

		while (SDL_PollEvent(&event))
		{
			switch (event.type)
			{
			case SDL_EVENT_GAMEPAD_ADDED:
				if (pad < (int)(sizeof(pads) / sizeof(pads[0])) && (pads[pad] = SDL_OpenGamepad(event.gdevice.which)) != NULL)
					pad++;
				break;
			case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
				if (SDL_GetTicks() - start >= DEAF_MS)
					open = 0;
				break;
			case SDL_EVENT_QUIT:
			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				open = 0;
				break;
			default:
				break;
			}
		}
		/* (drawn again now and then: the compositor may size the window after it opens, or drop a picture) */
		if (open && (!drawn || SDL_GetTicks() - drawn >= 500))
		{
			SDL_GetWindowSizeInPixels(window, &width, &height);
			page_draw(renderer, width, height, title, text);
			drawn = SDL_GetTicks();
		}
		SDL_Delay(16);
	}
	platform_log("first page: closed");
	for (index = 0; index < pad; index++)
		SDL_CloseGamepad(pads[index]);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	return 1;
}

#else

#include "ae_first_page.h"

int ae_first_page_show(const char *title, const char *text)
{
	(void)title;
	(void)text;
	return 0;
}

#endif
