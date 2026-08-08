; Exact DOS ABI bindings for semantic C data objects whose historical storage
; was outside the recovered translation-unit data segments.  Gameplay C sees
; only the typed public names; this linker boundary preserves their original
; segmented addresses.

TYPEALL_DATA SEGMENT WORD PUBLIC 'DATA'
        PUBLIC  _map_field_runtime_state
_map_field_runtime_state EQU $ + 062B4h
TYPEALL_DATA ENDS

        END
