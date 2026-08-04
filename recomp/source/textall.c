/* Original splash, text, title, sound, and layout translation unit. */

#define QMAJIK_TEXT_TRANSLATION_UNIT

#include "splash.c"
#include "reactld.c"
#include "actionou.c"
#include "drawtext.c"
#include "drawbox.c"
#include "waitui.c"
#include "title.c"
#include "sound.c"
#include "noise.c"

#define QMAJIK_SEGMENT 0x3625
#include "leaves.c"
#undef QMAJIK_SEGMENT

#define QMAJIK_PART 2
#include "textinit.c"
#undef QMAJIK_PART
#define QMAJIK_PART 1
#include "textinit.c"
#undef QMAJIK_PART

