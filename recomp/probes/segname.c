/* Probe Turbo C 2.01's segment-name command-line syntax. */

int segment_name_probe = 7;

int read_segment_name_probe(void)
{
    return segment_name_probe;
}

#pragma option -zCSECOND_TEXT

int second_segment_name_probe(void)
{
    return segment_name_probe + 1;
}
