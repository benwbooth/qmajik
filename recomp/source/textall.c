#include "qconst.h"
/* Original splash, text, title, sound, and layout translation unit. */

#define QMAJIK_TEXT_TRANSLATION_UNIT

#include "splash.c"
#include "reactld.c"
#include "options.c"
#include "drawtext.c"
#include "drawbox.c"
#include "waitui.c"
#include "title.c"
#include "sound.c"
#include "noise.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_DISPLAY
#include "coreutil.c"
#undef QMAJIK_SEGMENT

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "textinit.c"
#undef QMAJIK_PART
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "textinit.c"
#undef QMAJIK_PART

