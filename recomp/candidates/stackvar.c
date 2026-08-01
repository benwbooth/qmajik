/*
 * Pure-C formulation probes for Turbo C local-word stack allocation.
 *
 * The archived GRAPHC putimage public starts with two one-byte DEC SP
 * instructions, while a plain unsigned local produces SUB SP,2.  These
 * functions isolate legal C storage spellings that still expose a word at
 * BP-2.  They are a compiler probe only and are not linked into the port.
 */

extern void near consume_word(unsigned near *value);
extern void near consume_byte(unsigned char near *value);

unsigned huge word_local(unsigned input)
{
    unsigned value;

    value = input;
    consume_word(&value);
    return value;
}

unsigned huge byte_array(unsigned input)
{
    unsigned char value[2];

    *(unsigned near *)value = input;
    consume_word((unsigned near *)value);
    return *(unsigned near *)value;
}

struct byte_pair {
    unsigned char low;
    unsigned char high;
};

unsigned huge byte_struct(unsigned input)
{
    struct byte_pair value;

    *(unsigned near *)&value = input;
    consume_word((unsigned near *)&value);
    return *(unsigned near *)&value;
}

union word_bytes {
    unsigned word;
    struct byte_pair bytes;
};

unsigned huge byte_union(unsigned input)
{
    union word_bytes value;

    value.word = input;
    consume_word(&value.word);
    return value.word;
}

unsigned huge two_bytes(unsigned input)
{
    unsigned char high;
    unsigned char low;

    low = input;
    high = input >> 8;
    consume_byte(&low);
    consume_byte(&high);
    return low | ((unsigned)high << 8);
}

unsigned huge two_bytes_reversed(unsigned input)
{
    unsigned char low;
    unsigned char high;

    low = input;
    high = input >> 8;
    consume_byte(&low);
    consume_byte(&high);
    return low | ((unsigned)high << 8);
}
