/*
SDL_HEADLESS.C

The few SDL functions the platform units the server shares with the game
call (port_config.c, menu_files.c, browser.c, dsound_sdl.c, gl_functions.c,
and OpenCE's port_mods.c: a file read at an offset, load_order.toml written),
for a server built without SDL (tools/server_build.py): files and folders
with the C library, and no audio device or OpenGL to open. Each behaves as
SDL 3's does for what those units ask of it. Built with the host's ABI, as
SDL is; only SDL's headers are needed, for the declarations.
*/

#include <SDL3/SDL.h>

#include <errno.h>
#include <glob.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static char headless_error[128] = "";

static void headless_set_error(const char *text)
{
	snprintf(headless_error, sizeof(headless_error), "%s", text);
}

const char *SDL_GetError(void)
{
	return headless_error;
}

void SDL_free(void *memory)
{
	free(memory);
}

int SDL_strncasecmp(const char *first, const char *second, size_t length)
{
	return strncasecmp(first, second, length);
}

bool SDL_SetHint(const char *name, const char *value)
{
	(void)name;
	(void)value;
	return true;
}

/* ---------- files */

/* the whole file, with a NUL after it (as SDL's), or NULL */
void *SDL_LoadFile(const char *path, size_t *size)
{
	FILE *file = fopen(path, "rb");
	char *data = NULL;
	size_t length = 0, capacity = 0;

	if (size)
		*size = 0;
	if (!file)
	{
		headless_set_error(strerror(errno));
		return NULL;
	}
	for (;;)
	{
		size_t got;

		if (length + 4096 + 1 > capacity)
		{
			char *grown;

			capacity = capacity ? capacity * 2 : 65536;
			grown = realloc(data, capacity);
			if (!grown)
			{
				free(data);
				fclose(file);
				headless_set_error("out of memory");
				return NULL;
			}
			data = grown;
		}
		got = fread(data + length, 1, capacity - length - 1, file);
		length += got;
		if (got == 0)
			break;
	}
	if (ferror(file))
	{
		free(data);
		fclose(file);
		headless_set_error("read error");
		return NULL;
	}
	fclose(file);
	data[length] = 0;
	if (size)
		*size = length;
	return data;
}

bool SDL_SaveFile(const char *path, const void *data, size_t size)
{
	FILE *file = fopen(path, "wb");
	bool written;

	if (!file)
	{
		headless_set_error(strerror(errno));
		return false;
	}
	written = fwrite(data, 1, size, file) == size;
	return fclose(file) == 0 && written;
}

/* whether the path is there, and what it is */
bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info)
{
	struct stat status;

	if (stat(path, &status) != 0)
	{
		headless_set_error(strerror(errno));
		return false;
	}
	if (info)
	{
		memset(info, 0, sizeof(*info));
		info->type = S_ISREG(status.st_mode) ? SDL_PATHTYPE_FILE :
			S_ISDIR(status.st_mode) ? SDL_PATHTYPE_DIRECTORY : SDL_PATHTYPE_OTHER;
		info->size = (Uint64)status.st_size;
		info->modify_time = (SDL_Time)status.st_mtime * 1000000000;
		info->create_time = info->modify_time;
		info->access_time = (SDL_Time)status.st_atime * 1000000000;
	}
	return true;
}

/* the executable's folder, with a / after it */
const char *SDL_GetBasePath(void)
{
	static char base[PATH_MAX + 1];

	if (!base[0])
	{
		ssize_t length = readlink("/proc/self/exe", base, sizeof(base) - 2);
		char *slash;

		if (length <= 0)
		{
			headless_set_error("cannot find the executable");
			return NULL;
		}
		base[length] = 0;
		slash = strrchr(base, '/');
		if (slash)
			slash[1] = 0;
	}
	return base;
}

/* the folder, and the ones above it that it needs */
bool SDL_CreateDirectory(const char *path)
{
	char partial[PATH_MAX];
	size_t index;

	snprintf(partial, sizeof(partial), "%s", path);
	for (index = 1; partial[index]; index++)
	{
		if (partial[index] == '/')
		{
			partial[index] = 0;
			mkdir(partial, 0755);
			partial[index] = '/';
		}
	}
	if (mkdir(partial, 0755) != 0 && errno != EEXIST)
	{
		headless_set_error(strerror(errno));
		return false;
	}
	return true;
}

/* the names under path that match pattern (relative to path; * does not
cross a /), as one block SDL_free frees: the pointers, NULL, the names */
char **SDL_GlobDirectory(const char *path, const char *pattern, SDL_GlobFlags flags, int *count)
{
	char full[PATH_MAX];
	glob_t found;
	size_t prefix = strlen(path) + 1, bytes, index;
	char **names;
	char *text;

	(void)flags;
	if (count)
		*count = 0;
	snprintf(full, sizeof(full), "%s/%s", path, pattern);
	memset(&found, 0, sizeof(found));
	if (glob(full, 0, NULL, &found) != 0)
	{
		globfree(&found);
		return NULL;
	}
	bytes = (found.gl_pathc + 1) * sizeof(char *);
	for (index = 0; index < found.gl_pathc; index++)
		bytes += strlen(found.gl_pathv[index]) + 1;
	names = malloc(bytes);
	if (!names)
	{
		globfree(&found);
		return NULL;
	}
	text = (char *)(names + found.gl_pathc + 1);
	for (index = 0; index < found.gl_pathc; index++)
	{
		const char *name = found.gl_pathv[index];

		name += strlen(name) >= prefix ? prefix : strlen(name);
		names[index] = text;
		strcpy(text, name);
		text += strlen(name) + 1;
	}
	names[found.gl_pathc] = NULL;
	if (count)
		*count = (int)found.gl_pathc;
	globfree(&found);
	return names;
}

/* ---------- no devices */

SDL_Mutex *SDL_CreateMutex(void)
{
	headless_set_error("the server creates no SDL mutexes");
	return NULL;
}

void SDL_LockMutex(SDL_Mutex *mutex)
{
	(void)mutex;
}

void SDL_UnlockMutex(SDL_Mutex *mutex)
{
	(void)mutex;
}

Uint64 SDL_GetTicksNS(void)
{
	struct timespec now;

	if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
		return 0;
	return (Uint64)now.tv_sec * 1000000000ULL + (Uint64)now.tv_nsec;
}

void SDL_Delay(Uint32 milliseconds)
{
	struct timespec delay;

	delay.tv_sec = (time_t)(milliseconds / 1000);
	delay.tv_nsec = (long)(milliseconds % 1000) * 1000000L;
	while (nanosleep(&delay, &delay) != 0 && errno == EINTR)
		;
}

SDL_Thread *SDL_CreateThreadRuntime(SDL_ThreadFunction function, const char *name, void *data,
	SDL_FunctionPointer begin_thread, SDL_FunctionPointer end_thread)
{
	(void)function;
	(void)name;
	(void)data;
	(void)begin_thread;
	(void)end_thread;
	headless_set_error("the server starts no SDL threads");
	return NULL;
}

void SDL_DetachThread(SDL_Thread *thread)
{
	(void)thread;
}

bool SDL_GetWindowSizeInPixels(SDL_Window *window, int *width, int *height)
{
	(void)window;
	if (width)
		*width = 0;
	if (height)
		*height = 0;
	headless_set_error("the server has no window");
	return false;
}

SDL_Window *SDL_GL_GetCurrentWindow(void)
{
	headless_set_error("the server has no window");
	return NULL;
}

SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *window)
{
	(void)window;
	headless_set_error("the server has no display");
	return 0;
}

const SDL_DisplayMode *SDL_GetCurrentDisplayMode(SDL_DisplayID display)
{
	(void)display;
	headless_set_error("the server has no display");
	return NULL;
}

bool SDL_EnumerateDirectory(const char *path, SDL_EnumerateDirectoryCallback callback, void *userdata)
{
	(void)path;
	(void)callback;
	(void)userdata;
	headless_set_error("the server lists no folders by callback");
	return false;
}

SDL_FunctionPointer SDL_GL_GetProcAddress(const char *name)
{
	(void)name;
	headless_set_error("the server has no OpenGL");
	return NULL;
}

SDL_AudioDeviceID *SDL_GetAudioPlaybackDevices(int *count)
{
	if (count)
		*count = 0;
	headless_set_error("the server plays no sound");
	return NULL;
}

const char *SDL_GetAudioDeviceName(SDL_AudioDeviceID device)
{
	(void)device;
	return NULL;
}

void SDL_DestroyAudioStream(SDL_AudioStream *stream)
{
	(void)stream;
}

SDL_AudioDeviceID SDL_GetAudioStreamDevice(SDL_AudioStream *stream)
{
	(void)stream;
	return 0;
}

SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID device, const SDL_AudioSpec *specification,
	SDL_AudioStreamCallback callback, void *userdata)
{
	(void)device;
	(void)specification;
	(void)callback;
	(void)userdata;
	headless_set_error("the server plays no sound");
	return NULL;
}

bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *stream)
{
	(void)stream;
	return false;
}

bool SDL_PutAudioStreamData(SDL_AudioStream *stream, const void *buffer, int length)
{
	(void)stream;
	(void)buffer;
	(void)length;
	return false;
}

/* (port_mods.c, OpenCE's client-side mods, which the server shares with the
game: a stream is the C library's file) */
SDL_IOStream *SDL_IOFromFile(const char *file, const char *mode)
{
	FILE *stream = fopen(file, mode);

	if (!stream)
		headless_set_error(strerror(errno));
	return (SDL_IOStream *)stream;
}

Sint64 SDL_SeekIO(SDL_IOStream *context, Sint64 offset, SDL_IOWhence whence)
{
	FILE *stream = (FILE *)context;
	int origin = whence == SDL_IO_SEEK_CUR ? SEEK_CUR : whence == SDL_IO_SEEK_END ? SEEK_END : SEEK_SET;

	if (!stream || fseeko(stream, (off_t)offset, origin) != 0)
		return -1;
	return (Sint64)ftello(stream);
}

size_t SDL_ReadIO(SDL_IOStream *context, void *pointer, size_t size)
{
	return context ? fread(pointer, 1, size, (FILE *)context) : 0;
}

bool SDL_CloseIO(SDL_IOStream *context)
{
	return context ? fclose((FILE *)context) == 0 : true;
}

bool SDL_RemovePath(const char *path)
{
	struct stat information;

	if (stat(path, &information) == 0 && S_ISDIR(information.st_mode) ? rmdir(path) == 0 : unlink(path) == 0)
		return true;
	headless_set_error(strerror(errno));
	return false;
}

bool SDL_RenamePath(const char *oldpath, const char *newpath)
{
	if (rename(oldpath, newpath) == 0)
		return true;
	headless_set_error(strerror(errno));
	return false;
}

/* (xbox_textures.c's idle textures go after half a minute of time: OpenCE
build-242) the milliseconds since the first call */
Uint64 SDL_GetTicks(void)
{
	static struct timespec start;
	struct timespec now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	if (!start.tv_sec && !start.tv_nsec)
		start = now;
	return (Uint64)((Sint64)(now.tv_sec - start.tv_sec) * 1000 + (Sint64)(now.tv_nsec - start.tv_nsec) / 1000000);
}

/* (dsound_sdl.c's audio.channels "auto": no device, so no channels to count) */
bool SDL_GetAudioDeviceFormat(SDL_AudioDeviceID device, SDL_AudioSpec *spec, int *sample_frames)
{
	(void)device;
	if (spec)
	{
		spec->format = SDL_AUDIO_F32;
		spec->channels = 2;
		spec->freq = 48000;
	}
	if (sample_frames)
		*sample_frames = 0;
	return false;
}

