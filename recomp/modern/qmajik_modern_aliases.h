#ifndef QMAJIK_MODERN_ALIASES_H
#define QMAJIK_MODERN_ALIASES_H

/* Map the historical runtime surface only after the recovered declarations
   have been parsed.  This keeps those declarations from being rewritten into
   conflicting declarations of the host adapter itself. */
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
#define getc qmajik_host_getc
#define fflush qmajik_host_fflush
#define delay qmajik_host_delay
#define sound qmajik_host_sound
#define nosound qmajik_host_nosound
#define clock qmajik_host_clock
#define time qmajik_host_time
#define rand qmajik_host_rand
#define srand qmajik_host_srand
#define __abs__ qmajik_host_abs
#define itoa qmajik_host_itoa
#define open qmajik_host_file_open
#define read qmajik_host_file_read
#define close qmajik_host_file_close
#define filelength qmajik_host_file_length
#define farmalloc qmajik_host_farmalloc
#define farfree qmajik_host_farfree
/* The executable carries small far-string implementations whose historical
   names collide with libc in a flat address space. */
#define strlen qmajik_far_strlen
#define strcpy qmajik_far_strcpy
#define strcat qmajik_far_strcat

#endif
