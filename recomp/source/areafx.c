/* Bounded radial action application recovered from MAJIK.EXE. */

struct area_action {
    char unused_00[8];
    int definition;
};

struct area_definition {
    char unused_00[9];
    unsigned int flags;
    char unused_0b[22];
};

struct area_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct area_display_cell area_display_row[50];

struct area_shared_state {
    char unused_0000[0x13b];
    area_display_row far *display;
};

struct area_definition area_definitions[177];

extern struct area_shared_state area_shared;
extern int clamp_area_row(int row);
extern int clamp_area_column(int column);
extern void prepare_area_boundary(int center_row, int center_column,
                                  int row, int column,
                                  int draw_boundary);
extern void apply_area_cell(int row, int column,
                            struct area_action far *action);

int apply_bounded_area(struct area_action far *action, int radius,
                       int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int draw_boundary;
    int scan_column;
    register int distance;
    register int scan_row;

    minimum_row = center_row - radius;
    minimum_row = clamp_area_row(minimum_row);
    maximum_row = center_row + radius;
    maximum_row = clamp_area_row(maximum_row);
    minimum_column = center_column - radius;
    minimum_column = clamp_area_column(minimum_column);
    maximum_column = center_column + radius;
    maximum_column = clamp_area_column(maximum_column);

    if (radius > 4 && (action->definition & 0x7fff) > 5)
        radius = 5;

    if ((area_definitions[action->definition & 0x7fff].flags & 0x10) == 0)
        draw_boundary = 0;
    else
        draw_boundary = 1;

    scan_row = minimum_row;
    while (scan_row <= maximum_row) {
        prepare_area_boundary(center_row, center_column, scan_row,
                              minimum_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, scan_row,
                              maximum_column, draw_boundary);
        scan_row++;
    }
    scan_column = minimum_column;
    while (scan_column <= maximum_column) {
        prepare_area_boundary(center_row, center_column, minimum_row,
                              scan_column, draw_boundary);
        prepare_area_boundary(center_row, center_column, maximum_row,
                              scan_column, draw_boundary);
        scan_column++;
    }

    distance = 0;
    while (distance <= radius) {
        scan_row = center_row - distance;
        while (scan_row <= center_row + distance) {
            if (scan_row >= minimum_row && scan_row <= maximum_row) {
                if (center_column - distance >= minimum_column &&
                    (area_shared.display[scan_row]
                        [center_column - distance].flags & 2) != 0) {
                    apply_area_cell(scan_row, center_column - distance,
                                    action);
                    area_shared.display[scan_row]
                        [center_column - distance].flags &= 0xfd;
                }
                if (center_column + distance <= maximum_column &&
                    (area_shared.display[scan_row]
                        [center_column + distance].flags & 2) != 0) {
                    apply_area_cell(scan_row, center_column + distance,
                                    action);
                    area_shared.display[scan_row]
                        [center_column + distance].flags &= 0xfd;
                }
            }
            scan_row++;
        }

        scan_column = center_column - distance;
        while (scan_column <= center_column + distance) {
            if (scan_column >= minimum_column &&
                scan_column <= maximum_column) {
                if (center_row - distance >= minimum_row &&
                    (area_shared.display[center_row - distance]
                        [scan_column].flags & 2) != 0) {
                    apply_area_cell(center_row - distance, scan_column,
                                    action);
                    area_shared.display[center_row - distance]
                        [scan_column].flags &= 0xfd;
                }
                if (center_row + distance <= maximum_row &&
                    (area_shared.display[center_row + distance]
                        [scan_column].flags & 2) != 0) {
                    apply_area_cell(center_row + distance, scan_column,
                                    action);
                    area_shared.display[center_row + distance]
                        [scan_column].flags &= 0xfd;
                }
            }
            scan_column++;
        }
        distance++;
    }
    return 0;
}
