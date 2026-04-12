#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define MAXHINTS 32
#define MAXHINTLENGTH 64
#define MAXDEVICES 32
#define MAXNAME 256
#define MAXPATH 280
#define MAXCOMBO 16

static int device_matches(const char* name,
						  char hints[][MAXHINTLENGTH],
						  int nhints) {
	char haystack[MAXNAME];
	size_t i;
	for (i = 0; name[i]; i++) haystack[i] = (char)(name[i] | 0x20);
	haystack[i] = '\0';

	for (int h = 0; h < nhints; h++) {
		char needle[MAXHINTLENGTH];
		size_t j;
		for (j = 0; hints[h][j]; j++) needle[j] = (char)(hints[h][j] | 0x20);
		needle[j] = '\0';
		if (strstr(haystack, needle)) return 1;
	}
	return 0;
}

static int find_devices(char hints[][MAXHINTLENGTH],
						int nhints,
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
		if (strncmp(ent->d_name, "event", 5) != 0) continue;

		snprintf(out_paths[count], MAXPATH, "/dev/input/%s", ent->d_name);
		int fd = open(out_paths[count], O_RDONLY | O_NONBLOCK);
		if (fd < 0) continue;

		ioctl(fd, EVIOCGNAME(255), out_names[count]);

		unsigned long bits[4] = {0};
		ioctl(fd, EVIOCGBIT(0, sizeof(bits)), bits);
		int has_keys = !!(bits[EV_KEY / 64] & (1UL << (EV_KEY % 64)));
		close(fd);

		if (!has_keys) continue;
		if (nhints > 0 && !device_matches(out_names[count], hints, nhints))
			continue;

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
	if (write(fd, &ev, sizeof(ev)) != sizeof(ev)) perror("write");
}

static void send_combo(int fd, const int* keys, int n) {
	for (int i = 0; i < n; i++) emit(fd, EV_KEY, keys[i], 1);
	emit(fd, EV_SYN, SYN_REPORT, 0);
	for (int i = n - 1; i >= 0; i--) emit(fd, EV_KEY, keys[i], 0);
	emit(fd, EV_SYN, SYN_REPORT, 0);
}

typedef struct {
	int codes[MAXCOMBO];
	int n;
} KeyBuf;

static void keybuf_add(KeyBuf* buf, int code) {
	for (int i = 0; i < buf->n; i++)
		if (buf->codes[i] == code) return;
	if (buf->n < MAXCOMBO) buf->codes[buf->n++] = code;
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
		if (ev->value == 1)
			keybuf_add(buf, ev->code);
		else if (ev->value == 0)
			keybuf_remove(buf, ev->code);
		return;
	}
	if (ev->type == EV_SYN && ev->code == SYN_REPORT) {
		if (buf->n > 0) send_combo(out_fd, buf->codes, buf->n);
		return;
	}
}

static int load_hints_file(const char* path,
						   char hints[][MAXHINTLENGTH],
						   int max) {
	FILE* f = fopen(path, "r");
	if (!f) return 0;

	int count = 0;
	char line[MAXHINTLENGTH - 1];

	while (count < max && fgets(line, sizeof(line), f)) {
		int len = (int)strlen(line);
		while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' ||
						   line[len - 1] == ' '))
			line[--len] = '\0';
		if (len == 0) continue;
		if (line[0] == '#') continue;

		strncpy(hints[count], line, MAXHINTLENGTH - 1);
		hints[count][MAXHINTLENGTH - 1] = '\0';
		count++;
	}
	fclose(f);
	return count;
}

int main(int argc, char* argv[]) {
	char hints[MAXHINTS][MAXHINTLENGTH] = {0};
	int nhints = 0;

	/* args */
	for (int i = 1; i < argc; i++) {
		if ((strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--hint") == 0) &&
			i + 1 < argc) {
			strncpy(hints[nhints], argv[++i], MAXHINTLENGTH - 1);
			nhints++;
		} else {
			fprintf(stderr, "Unknown argument: %s\n", argv[i]);
			fprintf(stderr, "Usage: remap [-h <hint>]\n");
			return 1;
		}
	}

	if (nhints == 0) {
		const char* home = getenv("HOME");
		if (home) {
			char cfgpath[MAXPATH];
			snprintf(cfgpath, sizeof(cfgpath), "%s/.config/remap/hints", home);
			nhints = load_hints_file(cfgpath, hints, MAXHINTS);
			if (nhints > 0)
				fprintf(
					stderr, "[remap] %d hint(s) from %s\n", nhints, cfgpath);
		}
	}

	if (nhints == 0) {
		strncpy(hints[0], "huion", MAXHINTLENGTH - 1);
		nhints = 1;
	}

	fprintf(stderr, "[remap] hints: ");
	for (int i = 0; i < nhints; i++)
		fprintf(stderr, "'%s'%s", hints[i], i < nhints - 1 ? ", " : "\n");

	/* sending init */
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

	/* reading init */
	char paths[MAXDEVICES][MAXPATH];
	char names[MAXDEVICES][MAXNAME];
	int n = find_devices(hints, nhints, paths, names, MAXDEVICES);
	if (n == 0) {
		fprintf(stderr, "[remap] devices not found\n");
		return 1;
	}

	int fds[MAXDEVICES];
	int open_count = 0;
	for (int i = 0; i < n; i++) {
		fds[i] = open(paths[i], O_RDONLY | O_NONBLOCK);
		if (fds[i] < 0) {
			fprintf(stderr,
					"[remap] couldn't open %s: %s\n",
					paths[i],
					strerror(errno));
			continue;
		}
		open_count++;
	}

	if (open_count == 0) {
		fprintf(stderr, "[remap] no devices found\n");
		return 1;
	}

	/* poll loop */
	struct pollfd pfds[MAXDEVICES];
	for (int i = 0; i < n; i++) {
		pfds[i].fd = fds[i];
		pfds[i].events = POLLIN;
	}

	struct input_event ev;
	KeyBuf buf = {0};
	for (;;) {
		int ready = poll(pfds, n, -1);
		if (ready < 0) {
			if (errno == EINTR) continue;
			perror("poll");
			break;
		}
		for (int i = 0; i < n; i++) {
			if (!(pfds[i].revents & POLLIN)) continue;
			while (read(fds[i], &ev, sizeof(ev)) == sizeof(ev))
				handle_event(&ev, &buf, fd);
		}
	}

	ioctl(fd, UI_DEV_DESTROY);
	close(fd);
	return 0;
}
