#ifndef QMAJIK_FILE_API_H
#define QMAJIK_FILE_API_H

/* Buffered-file calls are declared after statusui.c's recovered Turbo C
   FILE layout, so they cannot live in the type-independent runtime header. */
#ifndef QMAJIK_MODERN
qmajik_dos_file far *fopen(char far *path, char far *mode);
int _fgetc(qmajik_dos_file far *file);
int fgetc(qmajik_dos_file far *file);
int fclose(qmajik_dos_file far *file);
#endif

#endif
