#include "doomgeneric.h"
#include "doomkeys.h"

#include <stdio.h>
extern uint64_t sleep(uint64_t msec);
extern uint64_t getticks();
extern void _render(void* src, size_t size);
extern void kbd_getkeys(char* keys);

#define KEYQUEUE_SIZE 16

static unsigned short s_KeyQueue[KEYQUEUE_SIZE];
static unsigned int s_KeyQueueWriteIndex = 0;
static unsigned int s_KeyQueueReadIndex = 0;

static unsigned char convertToDoomKey(unsigned int key) {
  switch (key) {
  case '\n':
    key = KEY_ENTER;
    break;
  case '\e':
    key = KEY_ESCAPE;
    break;
  case 'a':
    key = KEY_LEFTARROW;
    break;
  case 'd':
    key = KEY_RIGHTARROW;
    break;
  case 'w':
    key = KEY_UPARROW;
    break;
  case 's':
    key = KEY_DOWNARROW;
    break;
  case '\l':
  case 'r':
    key = KEY_FIRE;
    break;
  case ' ':
    key = KEY_USE;
    break;
  }
  /*
      case SDLK_LSHIFT:
      case SDLK_RSHIFT:
	key = KEY_RSHIFT;
	break;
      case SDLK_LALT:
      case SDLK_RALT:
	key = KEY_LALT;
	break;
      case SDLK_F2:
	key = KEY_F2;
	break;
      case SDLK_F3:
	key = KEY_F3;
	break;
      case SDLK_F4:
	key = KEY_F4;
	break;
      case SDLK_F5:
	key = KEY_F5;
	break;
      case SDLK_F6:
	key = KEY_F6;
	break;
      case SDLK_F7:
	key = KEY_F7;
	break;
      case SDLK_F8:
	key = KEY_F8;
	break;
      case SDLK_F9:
	key = KEY_F9;
	break;
      case SDLK_F10:
	key = KEY_F10;
	break;
      case SDLK_F11:
	key = KEY_F11;
	break;
      case SDLK_EQUALS:
      case SDLK_PLUS:
	key = KEY_EQUALS;
	break;
      case SDLK_MINUS:
	key = KEY_MINUS;
	break;
      default:
	key = tolower(key);
	break;
    }
  */
  return key;
}

static void addKeyToQueue(int pressed, unsigned int keyCode) {
  unsigned char key = convertToDoomKey(keyCode);

  unsigned short keyData = (pressed << 8) | key;

  s_KeyQueue[s_KeyQueueWriteIndex] = keyData;
  s_KeyQueueWriteIndex++;
  s_KeyQueueWriteIndex %= KEYQUEUE_SIZE;
}

char last_keys[1000] = {};

void update_keys() {
  // 1. syscall to get the keys
  // 2. iterate and add to queue if they map to doom keys
  // Question: how to decide whether it's key up or key down?
  // Probably have to diff with prior state.
  // If prior state was down and now it's not then up.
  // If prior state was up and now it's up then no change.
  // If prior state was down and now is down then no change.

  // How should this work? Probably we pass a pointer to an array in and the
  // syscall fills it somehow. Did we have something similar before? I only
  // recall simple values being returned like the timestamp.
  // How do we pass the string for print?
  // I think this is easier than I thought. The kernel can access user space
  // memory. So the kernel should just copy its key state in.
  char keys[1000];
  kbd_getkeys(keys);

  for (int i = 0; i < 1000; i++) {
    if (keys[i] == 1) {
      if (last_keys[i] == 0) {
	// key down
	printf("key down: %x\n", i);
	addKeyToQueue(1, i);
      }
    } else {
      if (last_keys[i] == 1) {
	// key up
	printf("key up: %x\n", i);
	addKeyToQueue(0, i);
      }
    }
    last_keys[i] = keys[i];
  }
}

int main(int argc, char** argv) {
  doomgeneric_Create(argc, argv);

  while (1) {
    doomgeneric_Tick();
  }

  return 0;
}

void DG_Init() {}

void DG_DrawFrame() {
  //  DG_ScreenBuffer;
  // DOOMGENERIC_RESX, DOOMGENERIC_RESY, 4
  // write screenbuffer to framebuffer
  _render(DG_ScreenBuffer, DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4);
  update_keys();
}

void DG_SleepMs(uint32_t sleepMs) {
  sleep((uint64_t)sleepMs);
}

uint32_t DG_GetTicksMs() {
  return getticks();
}

int DG_GetKey(int* pressed, unsigned char* doomKey) {
  if (s_KeyQueueReadIndex == s_KeyQueueWriteIndex) {
    // key queue is empty
    return 0;
  } else {
    unsigned short keyData = s_KeyQueue[s_KeyQueueReadIndex];
    s_KeyQueueReadIndex++;
    s_KeyQueueReadIndex %= KEYQUEUE_SIZE;

    *pressed = keyData >> 8;
    *doomKey = keyData & 0xFF;

    return 1;
  }

  return 0;
}

void DG_SetWindowTitle(const char* title) {}
