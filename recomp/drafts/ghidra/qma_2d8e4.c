/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_1b84 at 3bd6:1b84
 * Census entries: 33E6:1B84
 */


undefined2 __cdecl16far
FUN_3bd6_1b84(int param_1,int param_2,int *param_3,int *param_4,int param_5,int param_6)

{
  *param_3 = *(int *)(param_6 * 2 + 0x24) * param_5 + param_1;
  *param_4 = *(int *)(param_6 * 2 + 0x10) * param_5 + param_2;
  if (0x62 < *param_3) {
    *param_3 = 0x62;
  }
  if (*param_3 < 1) {
    *param_3 = 1;
  }
  if (0x30 < *param_4) {
    *param_3 = 0x30;
  }
  if (*param_3 < 1) {
    *param_3 = 1;
  }
  return 0;
}

