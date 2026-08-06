#ifndef QMAJIK_BESTIARY_ADDRESS_H
#define QMAJIK_BESTIARY_ADDRESS_H

/* Compact byte-addressed view for units that consume isolated bestiary
   tables without owning the complete serialized layout.  The forward
   declaration remains compatible when BESTDATA.C later supplies the full
   serialized structure in the same aggregate translation unit. */
struct bestiary_data_layout;
extern struct bestiary_data_layout bestiary_data;

#endif
