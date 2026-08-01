/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_03ea at 2de8:03ea
 * Census entries: 25F8:03EA
 */


int __cdecl16far FUN_2de8_03ea(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 local_4;
  
  uVar3 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) == 2) {
    iVar2 = 1;
    iVar1 = 0;
    for (local_4 = 1; local_4 < 9; local_4 = local_4 + 1) {
      if (*(int *)((int)DAT_5057_0108 + (*(int *)(iVar2 * 2 + 0x24) + param_1) * 400 +
                   (*(int *)(iVar2 * 2 + 0x10) + param_2) * 8 + 6) == 2) {
        iVar1 = iVar1 + 1;
      }
      iVar2 = *(int *)(iVar2 * 4 + 0x38);
    }
  }
  else {
    iVar1 = 0;
  }
  return iVar1;
}

