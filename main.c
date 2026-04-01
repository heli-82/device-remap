#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define MAXDEVICES 32
#define MAXNAME 256
#define MAXPATH 280

static int find_devices(const char* hint,
	char out_paths[][MAXPATH],
	char out_names[][MAXNAME],
	int max) {
	DIR* dir = opendir("/dev/input");
	if (!dir) {
		perror("opendir /dev/input");
		return 0;
	}

	struct dirent* ent;
	int count = 0;

	while ((ent = readdir(dir)) != NULL && count < max) {
		if (strncmp(ent->d_name, "event", 5) != 0)
			continue;

		snprintf(out_paths[count], MAXPATH, "/dev/input/%s", ent->d_name);
		int fd = open(out_paths[count], O_RDONLY | O_NONBLOCK);
		if (fd < 0)
			continue;

		ioctl(fd, EVIOCGNAME(255), out_names[count]);

		unsigned long bits[4] = {0};
		ioctl(fd, EVIOCGBIT(0, sizeof(bits)), bits);
		int has_keys = !!(bits[EV_KEY / 64] & (1UL << (EV_KEY % 64)));
		close(fd);

		if (!has_keys)
			continue;

		if (hint[0] != '\0') {
			char haystack[MAXNAME], needle[64];
			size_t i;
			for (i = 0; out_names[count][i]; i++)
				haystack[i] = (char)(out_names[count][i] | 0x20);
			haystack[i] = '\0';
			for (i = 0; hint[i]; i++) needle[i] = (char)(hint[i] | 0x20);
			needle[i] = '\0';
			if (!strstr(haystack, needle))
				continue;
		}

		count++;
	}
	closedir(dir);
	return count;
}

static void emit(int fd, int type, int code, int value) {
	struct input_event ev = {0};
	ev.type = type;
	ev.code = code;
	ev.value = value;

	if (write(fd, &ev, sizeof(ev)) != sizeof(ev)) {
		perror("write");
	}
}

static void send_combo(int fd, const int* keys, int n) {
	for (int i = 0; i < n; i++) emit(fd, EV_KEY, keys[i], 1);
	emit(fd, EV_SYN, SYN_REPORT, 0);

	for (int i = n - 1; i >= 0; i--) emit(fd, EV_KEY, keys[i], 0);
	emit(fd, EV_SYN, SYN_REPORT, 0);
}

#define MAXCOMBO 16

typedef struct {
	int codes[MAXCOMBO];
	int n;
} KeyBuf;

static void keybuf_add(KeyBuf* buf, int code) {
	for (int i = 0; i < buf->n; i++)  // no duplicates
		if (buf->codes[i] == code)
			return;
	if (buf->n < MAXCOMBO)
		buf->codes[buf->n++] = code;
}

static void keybuf_remove(KeyBuf* buf, int code) {
	for (int i = 0; i < buf->n; i++) {
		if (buf->codes[i] == code) {
			buf->codes[i] = buf->codes[--buf->n];
			return;
		}
	}
}

static void handle_event(const struct input_event* ev,
	KeyBuf* buf,
	int out_fd) {
	if (ev->type == EV_KEY) {
		if (ev->value == 1)	 // press
			keybuf_add(buf, ev->code);
		else if (ev->value == 0)  // release
			keybuf_remove(buf, ev->code);
		return;
	}

	if (ev->type == EV_SYN && ev->code == SYN_REPORT) {
		if (buf->n > 0)
			send_combo(out_fd, buf->codes, buf->n);
		return;
	}
}

int main(int argc, char* argv[]) {
	char* hint = (argc > 1) ? argv[1] : "huion";

	// initialization for sending keys
	int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if (fd < 0) {
		perror("open /dev/uinput");
		return 1;
	}

	ioctl(fd, UI_SET_EVBIT, EV_KEY);
	ioctl(fd, UI_SET_EVBIT, EV_SYN);

	for (int code = 0; code <= KEY_MAX; ++code) ioctl(fd, UI_SET_KEYBIT, code);

	struct uinput_setup setup = {0};
	setup.id.bustype = BUS_USB;
	setup.id.vendor = 0x04d9;
	setup.id.product = 0x1702;
	setup.id.version = 1;
	strncpy(setup.name, "Generic USB Keyboard", UINPUT_MAX_NAME_SIZE - 1);

	ioctl(fd, UI_DEV_SETUP, &setup);
	ioctl(fd, UI_DEV_CREATE);
	struct timespec ts = {0, 200000000L};
	nanosleep(&ts, NULL);

	// initialization for reading events
	char paths[MAXDEVICES][MAXPATH];
	char names[MAXDEVICES][MAXNAME];
	int n = find_devices(hint, paths, names, MAXDEVICES);
	if (n == 0) {
		perror("no devices with given name found");
		return 1;
	}

	int fds[MAXDEVICES];
	int open_count = 0;
	for (int i = 0; i < n; i++) {
		fds[i] = open(paths[i], O_RDONLY | O_NONBLOCK | O_NDELAY);
		if (fds[i] < 0) {
			fprintf(stderr, "[ERROR] %s - %s", paths[i], strerror(errno));
			continue;
		}
		open_count++;
	}

	if (open_count == 0) {
		perror("no devices, try `sudo remap`");
		return 1;
	}

	struct pollfd pfds[MAXDEVICES];
	for (int i = 0; i < n; i++) {
		pfds[i].fd = fds[i];
		pfds[i].events = POLLIN;
	}

	// polling and handling events
	struct input_event ev;
	KeyBuf buf = {0};
	for (;;) {
		int ready = poll(pfds, n, -1);
		if (ready < 0) {
			if (errno == EINTR)
				continue;
			perror("poll");
			break;
		}
		for (int i = 0; i < n; i++) {
			if (!(pfds[i].revents & POLLIN))
				continue;

			while (read(fds[i], &ev, sizeof(ev)) == sizeof(ev))
				handle_event(&ev, &buf, fd);
		}
	}

	ioctl(fd, UI_DEV_DESTROY);
	close(fd);
	return 0;
}
