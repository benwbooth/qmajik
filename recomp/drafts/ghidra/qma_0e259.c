/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_1249 at 1d01:1249
 * Census entries: 1511:1249
 */


int __cdecl16far FUN_1d01_1249(undefined4 param_1)

{
  int *piVar1;
  int iVar2;
  undefined2 uVar3;
  int *local_6;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  if (*(int *)(iVar2 + 0x15) == 0 && *(int *)(iVar2 + 0x17) == 0) {
    iVar2 = 0;
  }
  else {
    local_6 = (int *)*(undefined4 *)(iVar2 + 0x15);
    iVar2 = 0;
    while (*local_6 != 0) {
      piVar1 = (int *)local_6;
      local_6 = (int *)CONCAT22(local_6._2_2_,(int *)local_6 + 1);
      iVar2 = iVar2 + 1;
      if (*local_6 == 0) {
        local_6 = (int *)CONCAT22(local_6._2_2_,piVar1 + 2);
      }
    }
  }
  return iVar2;
}

