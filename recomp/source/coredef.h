#ifndef QMAJIK_CORE_UTILITY_RULES_H
#define QMAJIK_CORE_UTILITY_RULES_H

enum core_utility_rule {
    CORE_PANEL_ROW_MAXIMUM = 34,
    CORE_PANEL_COLUMN_MAXIMUM = 76,
    CORE_INTERIOR_ROW_MAXIMUM = 98,
    CORE_INTERIOR_COLUMN_MAXIMUM = 48,
    CORE_RECORD_DECAY_DIVISOR = 10,
    CORE_RANDOM_TEXT_CHARACTER_COUNT = 58,
    CORE_POINTER_RECORD_PREFIX_BYTES = 14
};

/* Nibble-spaced bits in the pointer-presence word.  These are enum values
   rather than preprocessor aliases so the compiler and debugger retain the
   fact that they form one mask type. */
enum core_pointer_presence_mask {
    CORE_POINTER_SMALL_PRESENT = 1,
    CORE_POINTER_MEDIUM_PRESENT = 16,
    CORE_POINTER_LARGE_PRESENT = 256,
    CORE_POINTER_EXTRA_PRESENT = 512
};

/* Shared shape of the core utility's pointer-presence record.  The
   definition belongs here so every recovered fragment uses one canonical
   declaration instead of carrying a private copy. */
struct pointer_flags {
    char before_pointers[CORE_POINTER_RECORD_PREFIX_BYTES];
    void far *large;
    void far *medium;
    void far *small;
    int extra;
};

#endif
