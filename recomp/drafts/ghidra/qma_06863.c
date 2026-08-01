/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2693 at 141d:2693
 * Census entries: 0C2D:2693
 */


undefined4 * __cdecl16far FUN_141d_2693(undefined4 *param_1,int param_2)

{
  undefined4 *local_6;
  int iStack_4;
  
  while( true ) {
    local_6 = (undefined4 *)param_1;
    iStack_4 = (int)((ulong)param_1 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) {
      return (undefined4 *)0x0;
    }
    if (*(int *)((int)local_6 + 0xe) == param_2) break;
    param_1 = (undefined4 *)*param_1;
  }
  return local_6;
}

