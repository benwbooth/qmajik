#ifndef QMAJIK_MODERN_HOST_H
#define QMAJIK_MODERN_HOST_H

/*
 * Native-host replacements for the small DOS, console, PC-speaker, and
 * Borland Graphics Interface surface used by the recovered C.  This header
 * is deliberately C89-shaped: the DOS build never includes it, while a
 * modern build defines QMAJIK_MODERN and maps the historical names to these
 * prefixed functions before qapi.h declares the recovered call graph.
 */

#ifdef QMAJIK_MODERN

#include <stddef.h>
#include <stdlib.h>
#include <time.h>

void qmajik_host_initgraph(int *driver, int *mode, char *driver_path);
void qmajik_host_closegraph(void);
void qmajik_host_restorecrtmode(void);
int qmajik_host_graphresult(void);
void *qmajik_host_grapherrormsg(int error_code);
void *qmajik_host_getdrivername(void);
int qmajik_host_getgraphmode(void);
void qmajik_host_setgraphmode(int mode);
int qmajik_host_cleardevice(void);
void qmajik_host_setcolor(int color);
void qmajik_host_setbkcolor(int color);
void qmajik_host_setfillstyle(int pattern, int color);
void qmajik_host_setlinestyle(int style, unsigned pattern, int thickness);
void qmajik_host_setwritemode(int mode);
void qmajik_host_settextjustify(int horizontal, int vertical);
void qmajik_host_settextstyle(int font, int direction, int char_size);
void qmajik_host_setusercharsize(int x_numerator, int x_denominator,
                                 int y_numerator, int y_denominator);
void qmajik_host_getviewsettings(void *settings);
int qmajik_host_getx(void);
int qmajik_host_gety(void);
void qmajik_host_gotoxy(int column, int row);
int qmajik_host_moveto(int x, int y);
int qmajik_host_textheight(const char *text);
int qmajik_host_textwidth(const char *text);
void qmajik_host_outtext(const char *text);
void qmajik_host_outtextxy(int x, int y, const char *text);
void qmajik_host_putpixel(int x, int y, int color);
void qmajik_host_rectangle(int left, int top, int right, int bottom);
void qmajik_host_line(int left, int top, int right, int bottom);
void qmajik_host_circle(int x, int y, int radius);
int qmajik_host_imagesize(int left, int top, int right, int bottom);
void qmajik_host_getimage(int left, int top, int right, int bottom,
                          void *image);
/* BGI has both a normal pointer call and a recovered Turbo-C
   offset/segment call.  The host accepts both at this boundary. */
int qmajik_host_putimage(int left, int top, ...);

int qmajik_host_bioskey(int command);
int qmajik_host_getch(void);
int qmajik_host_kbhit(void);
void qmajik_host_delay(unsigned milliseconds);
void qmajik_host_sound(unsigned frequency);
void qmajik_host_nosound(void);
long qmajik_host_clock(void);
long qmajik_host_time(void *timer, int unused_timezone);
int qmajik_host_abs(int value);
char *qmajik_host_itoa(int value, char *text, int radix);

/* The recovered API calls open with either two or three arguments. */
int qmajik_host_file_open(const char *path, int flags, ...);
int qmajik_host_file_read(int handle, void *buffer, unsigned count);
int qmajik_host_file_close(int handle);
int qmajik_host_file_length(int handle);
void *qmajik_host_farmalloc(unsigned long bytes);
void qmajik_host_farfree(void *memory);

/* Present the software framebuffer and pump pending SDL events.  A native
   entry point may call this at its frame boundary; delay/getch also present
   so the recovered code remains visible when it only uses DOS timing calls. */
void qmajik_host_present(void);
void qmajik_host_shutdown(void);

/* Historical names used by the recovered C.  They are aliases, not new
   declarations, so Turbo C's symbol names and object bytes are unchanged. */
#ifndef QMAJIK_MODERN_IMPLEMENTATION
/* The status screen uses Turbo C's buffered FILE layout directly.  These
   aliases are implemented by a host-owned record with the same leading
   fields, while its native FILE is kept private to the shim. */
#define fopen qmajik_host_fopen
#define _fgetc qmajik_host_fgetc
#define fgetc qmajik_host_fgetc
#define fclose qmajik_host_fclose
#define initgraph qmajik_host_initgraph
#define closegraph qmajik_host_closegraph
#define restorecrtmode qmajik_host_restorecrtmode
#define graphresult qmajik_host_graphresult
#define grapherrormsg qmajik_host_grapherrormsg
#define getdrivername qmajik_host_getdrivername
#define getgraphmode qmajik_host_getgraphmode
#define setgraphmode qmajik_host_setgraphmode
#define cleardevice qmajik_host_cleardevice
#define setcolor qmajik_host_setcolor
#define setbkcolor qmajik_host_setbkcolor
#define setfillstyle qmajik_host_setfillstyle
#define setlinestyle qmajik_host_setlinestyle
#define setwritemode qmajik_host_setwritemode
#define settextjustify qmajik_host_settextjustify
#define settextstyle qmajik_host_settextstyle
#define setusercharsize qmajik_host_setusercharsize
#define getviewsettings qmajik_host_getviewsettings
#define getx qmajik_host_getx
#define gety qmajik_host_gety
#define gotoxy qmajik_host_gotoxy
#define moveto qmajik_host_moveto
#define textheight qmajik_host_textheight
#define textwidth qmajik_host_textwidth
#define outtext qmajik_host_outtext
#define outtextxy qmajik_host_outtextxy
#define putpixel qmajik_host_putpixel
#define rectangle qmajik_host_rectangle
#define line(left, top, right, bottom) \
    qmajik_host_line((left), (top), (right), (bottom))
#define circle(x, y, radius) qmajik_host_circle((x), (y), (radius))
#define imagesize qmajik_host_imagesize
#define getimage qmajik_host_getimage
#define putimage qmajik_host_putimage
#define bioskey qmajik_host_bioskey
#define getch qmajik_host_getch
#define kbhit qmajik_host_kbhit
#define delay qmajik_host_delay
#define sound qmajik_host_sound
#define nosound qmajik_host_nosound
#define clock qmajik_host_clock
#define time qmajik_host_time
#define __abs__ qmajik_host_abs
#define itoa qmajik_host_itoa
#define open qmajik_host_file_open
#define read qmajik_host_file_read
#define close qmajik_host_file_close
#define filelength qmajik_host_file_length
#define farmalloc qmajik_host_farmalloc
#define farfree qmajik_host_farfree
#endif

#endif /* QMAJIK_MODERN */

#endif /* QMAJIK_MODERN_HOST_H */
