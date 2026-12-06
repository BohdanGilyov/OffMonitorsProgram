#ifndef OFFMONITORS_SCREENS_H
#define OFFMONITORS_SCREENS_H

#include <windows.h>

enum { MAX_SCREENS = 9 };

BOOL screens_init(HINSTANCE instance);
int screens_refresh(void);
BOOL screen_toggle(int index);
BOOL screen_is_black(int index);
const wchar_t *screen_device(int index);
void screens_restore(void);

#endif
