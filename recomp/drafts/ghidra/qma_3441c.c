/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0c2c at 437f:0c2c
 * Census entries: 3B8F:0C2C
 */


undefined4 * __cdecl16far FUN_437f_0c2c(undefined4 *param_1,int param_2,int param_3)

{
  undefined4 *puVar1;
  undefined4 *local_6;
  int iStack_4;
  
  puVar1 = (undefined4 *)*param_1;
  while( true ) {
    local_6 = (undefined4 *)puVar1;
    iStack_4 = (int)((ulong)puVar1 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) {
      return (undefined4 *)0x0;
    }
    if ((*(int *)(local_6 + 6) == param_3) && (*(int *)((int)local_6 + 0x16) == param_2)) break;
    puVar1 = (undefined4 *)*puVar1;
  }
  FUN_437f_0d64((undefined4 *)param_1,param_1._2_2_,local_6,iStack_4,0x4fe3);
  return local_6;
}

