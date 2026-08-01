/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_0007 at 2de8:0007
 * Census entries: 25F8:0007
 */


int __cdecl16far FUN_2de8_0007(undefined4 *param_1)

{
  int iVar1;
  
  iVar1 = 0;
  while ((undefined4 *)param_1 != (undefined4 *)0x0 || param_1._2_2_ != 0) {
    iVar1 = iVar1 + 1;
    while (((undefined4 *)param_1 != (undefined4 *)0x0 || param_1._2_2_ != 0 &&
           ((*(uint *)((undefined4 *)param_1 + 4) & 1) != 0))) {
      param_1 = (undefined4 *)*param_1;
    }
    if ((undefined4 *)param_1 != (undefined4 *)0x0 || param_1._2_2_ != 0) {
      param_1 = (undefined4 *)*param_1;
    }
  }
  return iVar1;
}

