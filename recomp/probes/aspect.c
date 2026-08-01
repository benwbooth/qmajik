/*
 * Source-shape probe for the private radius/aspect helper located between
 * GRAPHC setfillpattern and arc.
 */

static int xasp;
static int yasp;

static int near pascal scale_radius(unsigned radius)
{
    return radius * (long)xasp / yasp;
}

int call_scale_radius(unsigned radius)
{
    return scale_radius(radius);
}
