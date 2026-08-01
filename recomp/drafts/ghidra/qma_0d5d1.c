/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_05c1 at 1d01:05c1
 * Census entries: 1511:05C1
 */


undefined2 __cdecl16far FUN_1d01_05c1(undefined1 *param_1,int param_2)

{
  int iVar1;
  
  for (iVar1 = 0; iVar1 < param_2; iVar1 = iVar1 + 1) {
    *param_1 = 0;
    param_1 = (undefined1 *)CONCAT22(param_1._2_2_,(undefined1 *)param_1 + 1);
  }
  return 0;
}

