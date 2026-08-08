#ifndef QMAJIK_HANDLER_CATALOG_H
#define QMAJIK_HANDLER_CATALOG_H

/* Handler zero means no callback.  All other record handlers index this
   single dispatch table; each call site gives the selected entry the
   signature appropriate for that record kind. */
#define qmajik_effect_handler_table type_catalog.effect_handlers

#endif
