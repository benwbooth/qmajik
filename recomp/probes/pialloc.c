struct one_word {
    unsigned value;
};

struct two_bytes {
    unsigned char low;
    unsigned char high;
};

union word_bytes {
    unsigned value;
    unsigned char bytes[2];
};

extern void far consume_word(unsigned far *value);
extern void far consume_byte(unsigned char far *value);

void huge scalar(void)
{
    unsigned width;
    consume_word(&width);
}

void huge one_element_array(void)
{
    unsigned width[1];
    consume_word(width);
}

void huge word_struct(void)
{
    struct one_word width;
    consume_word(&width.value);
}

void huge byte_array(void)
{
    unsigned char width[2];
    consume_word((unsigned *)width);
}

void huge byte_struct(void)
{
    struct two_bytes width;
    consume_word((unsigned *)&width);
}

void huge word_union(void)
{
    union word_bytes width;
    consume_word(&width.value);
}

void huge two_chars(void)
{
    unsigned char low;
    unsigned char high;
    consume_byte(&low);
    consume_byte(&high);
}

void huge nested_chars(void)
{
    unsigned char low;
    consume_byte(&low);
    {
        unsigned char high;
        consume_byte(&high);
    }
}

void huge two_arrays(void)
{
    unsigned char low[1];
    unsigned char high[1];
    consume_byte(low);
    consume_byte(high);
}
