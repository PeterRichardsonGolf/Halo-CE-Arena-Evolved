/*
UPDATE.H

What the desktop self-updater (updater.c) needs of the system: a download
over HTTPS, and putting files in place of the running game's and starting
it again. posix_update.c does it on Linux (Mbed TLS, the system's
certificate authorities), win32_update.c on Windows (WinHTTP). The Android
app updates itself in Java (port/android).

And a request over HTTPS with its answer kept in memory (update_request),
which the community server's leaderboards and daily challenges ask with
(community_net.c), on every platform: posix_update.c's on Linux and in the
Android, Linux desktop and PS5 hosts (port/android/host/host_https.c, which
the guests reach through port/android/guest/runtime/guest_misc.c),
win32_update.c's on Windows, the Switch's ssl service
(port/switch/host/host_https.c) and the browser's (port/web/src/web_https.c).

Only integers and strings cross here: the two sides are compiled with
different structure layouts.
*/

#ifndef UPDATE_H
#define UPDATE_H

/* bytes received so far, of total (0 when the size is not known) */
typedef void (*update_progress_proc)(void *context, unsigned long long received, unsigned long long total);

/* fetches the https:// url (following redirects) into the file at path,
with the certificate and host name checked, and no more than maximum bytes
of it; 1 on success, else 0 and why in error */
int update_download(const char *url, const char *path, unsigned long long maximum, update_progress_proc progress,
	void *context, char *error, int error_size);

/* sends one request to the https:// url (no redirects followed): method
"GET" or "POST", with the header lines in headers (each ending in "\r\n", or
NULL) and the text in body (NULL for none), and keeps up to response_size - 1
bytes of the answer's body in response, NUL terminated. The certificate and
host name are checked as update_download's. The answer's HTTP status,
whatever it is; 0 when none came, and why in error */
int update_request(const char *method, const char *url, const char *headers, const char *body, char *response,
	int response_size, char *error, int error_size);

/* one HTTP request (update_https_request's answer): the status (0 if none
came), the response's headers as received ("Name: value" lines, each ended
by "\n"), and its body (malloc'd, NUL terminated: the caller frees it) */
struct update_response
{
	int status;
	char headers[4096];
	char *body;
	unsigned long body_size;
};

/* a request (method "GET", "PUT", "DELETE", "POST") to an https:// url, or
an http:// one on this machine (127.0.0.1, localhost: a test's), with
extra header lines (each ended by "\r\n"; may be NULL) and a body (may be
NULL); no redirect followed, at most maximum bytes of body taken, the
certificate and host name checked; 1 if an answer came (response holds it),
else 0 and why in error. Any thread may make one */
int update_https_request(const char *method, const char *url, const char *headers, const void *body,
	unsigned long body_size, unsigned long maximum, struct update_response *response, char *error, int error_size);

/* a total time, in milliseconds, for this thread's next update_https_request (connect, handshake and the whole answer; the name's lookup
is the system's); 0 for none, as before. Set it before the request and clear it (0) after */
void update_https_deadline(unsigned long milliseconds);

/* the full path of this executable; 1 on success */
int update_executable_path(char *path, int size);

/* puts the file at new_path in place of the one at path, which is renamed
to old_path first (a running executable can be renamed, not overwritten),
keeping its permissions; 1 on success */
int update_replace_file(const char *path, const char *new_path, const char *old_path);

/* makes the file at path executable, where the system has such a thing (a
file new to the game's folder is not, from update_replace_file); 1 on
success */
int update_make_executable(const char *path);

/* deletes the file (or empty folder) at path, if there is one */
void update_delete_file(const char *path);

/* makes the directory at path, if there is none; 1 when it is there */
int update_make_directory(const char *path);

/* macOS: the app bundle in the release's zip at zip_path (unpacked in a
folder beside the zip, by ditto) put in place of the app at app_path, the
old one moved into the zip's folder (old.app); 1 on success, else 0 and why
in error. Not on other systems */
int update_install_app(const char *zip_path, const char *app_path, char *error, int error_size);

/* deletes the file or folder at path, and all in it; macOS only */
void update_delete_tree(const char *path);

/* starts the executable at path (on macOS, an app bundle's path: a new
instance of it opened) as a process of its own, with no arguments,
this process's environment and none of its files; 1 on success */
int update_launch(const char *path);

#endif
