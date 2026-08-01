/*
 * Pure-C formulation search corpus for the private GRAPHC helpers.
 *
 * The functions intentionally repeat semantics with different legal Turbo C
 * spellings.  qmajik-recomp compares their generated OMF bytes with the
 * archived helper bodies; this file is not linked into the recovered module.
 */

char far *near pascal copy0(
    char far *destination,
    const char far *source)
{
    register char far *output;

    output = destination;
    while ((*output++ = *source++) != '\0') {
    }
    return destination;
}

char far *near pascal copy1(
    register char far *destination,
    register const char far *source)
{
    char far *result;

    result = destination;
    while ((*destination++ = *source++) != '\0') {
    }
    return result;
}

char far *near pascal copy2(
    register char far *destination,
    register const char far *source)
{
    char far *result = destination;

    do {
        *destination = *source;
        ++destination;
        ++source;
    } while (*(source - 1) != '\0');
    return result;
}

char far *near pascal copy3(
    register char far *destination,
    register const char far *source)
{
    char far *result = destination;
    char value;

    do {
        value = *source++;
        *destination++ = value;
    } while (value != '\0');
    return result;
}

char far *near pascal copy4(
    char far *destination,
    const char far *source)
{
    register unsigned index;

    index = 0;
    do {
        destination[index] = source[index];
    } while (source[index++] != '\0');
    return destination;
}

void near pascal upper0(register char far *text)
{
    while (*text != '\0') {
        if (*text >= 'a' && *text <= 'z') {
            *text &= 0x5f;
        }
        ++text;
    }
}

void near pascal upper1(register char far *text)
{
    register char value;

    while ((value = *text) != '\0') {
        if (value >= 'a' && value <= 'z') {
            *text = value & 0x5f;
        }
        ++text;
    }
}

void near pascal upper2(register char far *text)
{
    register char value;

    for (value = *text; value != '\0'; value = *++text) {
        if (value >= 'a' && value <= 'z') {
            *text = value - ('a' - 'A');
        }
    }
}

void near pascal upper3(register char far *text)
{
    register unsigned char value;

    while ((value = *text) != '\0') {
        if ((unsigned char)(value - 'a') <= 'z' - 'a') {
            *text = value & 0x5f;
        }
        ++text;
    }
}

char far *near pascal end0(register char far *text)
{
    while (*text != '\0') {
        ++text;
    }
    return text;
}

char far *near pascal end1(register char far *text)
{
    register char far *cursor = text;

    while (*cursor++ != '\0') {
    }
    return cursor - 1;
}

int near pascal compare0(
    register const unsigned char far *left,
    register const unsigned char far *right,
    register unsigned length)
{
    register int difference;

    do {
        difference = *left++ - *right++;
    } while (difference == 0 && --length != 0);
    return (signed char)difference;
}

int near pascal compare1(
    register const unsigned char far *left,
    register const unsigned char far *right,
    register unsigned length)
{
    while (--length != 0 && *left == *right) {
        ++left;
        ++right;
    }
    return (signed char)(*left - *right);
}

void near move0(
    register unsigned char far *destination,
    register const unsigned char far *source,
    register unsigned length)
{
    while (length-- != 0) {
        *destination++ = *source++;
    }
}

void near move1(
    register unsigned char far *destination,
    register const unsigned char far *source,
    register unsigned length)
{
    do {
        *destination++ = *source++;
    } while (--length != 0);
}
