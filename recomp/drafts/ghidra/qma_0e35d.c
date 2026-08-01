/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_134d at 1d01:134d
 * Census entries: 1511:134D
 */


int __cdecl16far FUN_1d01_134d(undefined4 param_1,int param_2)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  int *local_6;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  if ((*(int *)(iVar1 + 0x19) != 0 || *(int *)(iVar1 + 0x1b) != 0) &&
     (local_6 = (int *)*(undefined4 *)(iVar1 + 0x19), *local_6 != 0)) {
    iVar1 = 0;
    iVar2 = 1;
    while (*local_6 != 0) {
      if (iVar2 == param_2) {
        return iVar1;
      }
      while( true ) {
        if (*local_6 == 0) break;
        iVar1 = iVar1 + 1;
        local_6 = (int *)CONCAT22(local_6._2_2_,(int *)local_6 + 1);
      }
      iVar1 = iVar1 + 1;
      iVar2 = iVar2 + 1;
      local_6 = (int *)CONCAT22(local_6._2_2_,(int *)local_6 + 1);
    }
  }
  return 0;
}

