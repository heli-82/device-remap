#ifndef HCODES
#define HCODES

#include <linux/input.h>
#include <string.h>

typedef struct {
	const char* name;
	int code;
} KeyEntry;

#ifndef KEY_PROG5
#define KEY_PROG5 204
#endif
#ifndef KEY_PROG6
#define KEY_PROG6 205
#endif
#ifndef KEY_PROG7
#define KEY_PROG7 206
#endif
#ifndef KEY_PROG8
#define KEY_PROG8 207
#endif

static const KeyEntry KEY_TABLE[] = {
	/* Programmable buttons */
	{"KEY_PROG1", KEY_PROG1},
	{"KEY_PROG2", KEY_PROG2},
	{"KEY_PROG3", KEY_PROG3},
	{"KEY_PROG4", KEY_PROG4},
	{"KEY_PROG5", KEY_PROG5},
	{"KEY_PROG6", KEY_PROG6},
	{"KEY_PROG7", KEY_PROG7},
	{"KEY_PROG8", KEY_PROG8},
	/* Mouse buttons */
	{"BTN_0", BTN_0},
	{"BTN_1", BTN_1},
	{"BTN_2", BTN_2},
	{"BTN_3", BTN_3},
	{"BTN_4", BTN_4},
	{"BTN_5", BTN_5},
	{"BTN_6", BTN_6},
	{"BTN_7", BTN_7},
	{"BTN_8", BTN_8},
	{"BTN_9", BTN_9},
	{"BTN_LEFT", BTN_LEFT},
	{"BTN_RIGHT", BTN_RIGHT},
	{"BTN_MIDDLE", BTN_MIDDLE},
	{"BTN_SIDE", BTN_SIDE},
	{"BTN_EXTRA", BTN_EXTRA},
	/* Mods */
	{"KEY_LEFTCTRL", KEY_LEFTCTRL},
	{"KEY_RIGHTCTRL", KEY_RIGHTCTRL},
	{"KEY_LEFTSHIFT", KEY_LEFTSHIFT},
	{"KEY_RIGHTSHIFT", KEY_RIGHTSHIFT},
	{"KEY_LEFTALT", KEY_LEFTALT},
	{"KEY_RIGHTALT", KEY_RIGHTALT},
	{"KEY_LEFTMETA", KEY_LEFTMETA},
	{"KEY_RIGHTMETA", KEY_RIGHTMETA},
	/* Cmds */
	{"KEY_ESC", KEY_ESC},
	{"KEY_TAB", KEY_TAB},
	{"KEY_ENTER", KEY_ENTER},
	{"KEY_BACKSPACE", KEY_BACKSPACE},
	{"KEY_DELETE", KEY_DELETE},
	{"KEY_SPACE", KEY_SPACE},
	{"KEY_CAPSLOCK", KEY_CAPSLOCK},
	/* Arrows */
	{"KEY_UP", KEY_UP},
	{"KEY_DOWN", KEY_DOWN},
	{"KEY_LEFT", KEY_LEFT},
	{"KEY_RIGHT", KEY_RIGHT},
	{"KEY_HOME", KEY_HOME},
	{"KEY_END", KEY_END},
	{"KEY_PAGEUP", KEY_PAGEUP},
	{"KEY_PAGEDOWN", KEY_PAGEDOWN},
	/* Fns */
	{"KEY_F1", KEY_F1},
	{"KEY_F2", KEY_F2},
	{"KEY_F3", KEY_F3},
	{"KEY_F4", KEY_F4},
	{"KEY_F5", KEY_F5},
	{"KEY_F6", KEY_F6},
	{"KEY_F7", KEY_F7},
	{"KEY_F8", KEY_F8},
	{"KEY_F9", KEY_F9},
	{"KEY_F10", KEY_F10},
	{"KEY_F11", KEY_F11},
	{"KEY_F12", KEY_F12},
	/* Letters */
	{"KEY_A", KEY_A},
	{"KEY_B", KEY_B},
	{"KEY_C", KEY_C},
	{"KEY_D", KEY_D},
	{"KEY_E", KEY_E},
	{"KEY_F", KEY_F},
	{"KEY_G", KEY_G},
	{"KEY_H", KEY_H},
	{"KEY_I", KEY_I},
	{"KEY_J", KEY_J},
	{"KEY_K", KEY_K},
	{"KEY_L", KEY_L},
	{"KEY_M", KEY_M},
	{"KEY_N", KEY_N},
	{"KEY_O", KEY_O},
	{"KEY_P", KEY_P},
	{"KEY_Q", KEY_Q},
	{"KEY_R", KEY_R},
	{"KEY_S", KEY_S},
	{"KEY_T", KEY_T},
	{"KEY_U", KEY_U},
	{"KEY_V", KEY_V},
	{"KEY_W", KEY_W},
	{"KEY_X", KEY_X},
	{"KEY_Y", KEY_Y},
	{"KEY_Z", KEY_Z},
	/* Nums */
	{"KEY_0", KEY_0},
	{"KEY_1", KEY_1},
	{"KEY_2", KEY_2},
	{"KEY_3", KEY_3},
	{"KEY_4", KEY_4},
	{"KEY_5", KEY_5},
	{"KEY_6", KEY_6},
	{"KEY_7", KEY_7},
	{"KEY_8", KEY_8},
	{"KEY_9", KEY_9},
	/* Symbols */
	{"KEY_MINUS", KEY_MINUS},
	{"KEY_EQUAL", KEY_EQUAL},
	{"KEY_LEFTBRACE", KEY_LEFTBRACE},
	{"KEY_RIGHTBRACE", KEY_RIGHTBRACE},
	{"KEY_SEMICOLON", KEY_SEMICOLON},
	{"KEY_APOSTROPHE", KEY_APOSTROPHE},
	{"KEY_GRAVE", KEY_GRAVE},
	{"KEY_BACKSLASH", KEY_BACKSLASH},
	{"KEY_COMMA", KEY_COMMA},
	{"KEY_DOT", KEY_DOT},
	{"KEY_SLASH", KEY_SLASH},
	/* Media */
	{"KEY_VOLUMEUP", KEY_VOLUMEUP},
	{"KEY_VOLUMEDOWN", KEY_VOLUMEDOWN},
	{"KEY_MUTE", KEY_MUTE},
	{"KEY_BRIGHTNESSUP", KEY_BRIGHTNESSUP},
	{"KEY_BRIGHTNESSDOWN", KEY_BRIGHTNESSDOWN},
	{"", 0}
};

static int keyname_to_code(const char* name) {
	for (int i = 0; KEY_TABLE[i].name; i++)
		if (strcmp(KEY_TABLE[i].name, name) == 0)
			return KEY_TABLE[i].code;
	return -1;
}

static const char* key_name(int code) {
	for (int i = 0; KEY_TABLE[i].name; i++)
		if (KEY_TABLE->code == code)
			return KEY_TABLE[i].name;
	return "";
}

#endif
