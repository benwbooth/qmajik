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

#ifndef QMAJIK_DEFAULT_GAME_ROOT
#define QMAJIK_DEFAULT_GAME_ROOT "."
#endif

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* The recovered sources use Turbo C's 16-bit int.  Host callbacks name that
   type explicitly when they receive a pointer to game-owned integer data. */
typedef signed short qmajik_dos_int;
typedef int qmajik_host_int;

void qmajik_host_initgraph(qmajik_dos_int *driver,
                           qmajik_dos_int *mode,
                           char *driver_path);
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
int qmajik_host_putimage(int left, int top, void *image, int operation);

int qmajik_host_bioskey(int command);
int qmajik_host_getch(void);
int qmajik_host_kbhit(void);
int qmajik_host_getc(void *stream);
int qmajik_host_fflush(void *stream);
void qmajik_host_delay(unsigned milliseconds);
void qmajik_host_spin_delay(qmajik_dos_int iterations);
int qmajik_host_audio_available(void);
void qmajik_host_sound(unsigned frequency);
void qmajik_host_nosound(void);
long qmajik_host_clock(void);
long qmajik_host_time(void *timer, int unused_timezone);
int qmajik_host_rand(void);
void qmajik_host_srand(unsigned short seed);
qmajik_dos_int qmajik_host_abs(qmajik_dos_int value);
char *qmajik_host_itoa(int value, char *text, int radix);

/* The recovered API calls open with either two or three arguments. */
int qmajik_host_file_open(const char *path, int flags, ...);
int qmajik_host_file_read(int handle, void *buffer, unsigned count);
int qmajik_host_file_close(int handle);
int qmajik_host_file_length(int handle);
void *qmajik_host_farmalloc(unsigned long bytes);
void qmajik_host_farfree(void *memory);
void *qmajik_host_fopen(const char *path, const char *mode);
int qmajik_host_fgetc(void *file);
int qmajik_host_fclose(void *file);

/* Recovered far-string helpers are renamed away from libc in a flat native
   address space. */
qmajik_dos_int qmajik_far_strlen(char *text);
qmajik_dos_int qmajik_far_strcpy(char *destination, char *source);
qmajik_dos_int qmajik_far_strcat(char *destination, char *source);

/* Present the software framebuffer and pump pending SDL events.  A native
   entry point may call this at its frame boundary; delay/getch also present
   so the recovered code remains visible when it only uses DOS timing calls. */
void qmajik_host_present(void);
void qmajik_host_shutdown(void);

#endif /* QMAJIK_MODERN */

#endif /* QMAJIK_MODERN_HOST_H */
