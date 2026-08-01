/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_0495 at 2de8:0495
 * Census entries: 25F8:0495
 */


undefined2 __cdecl16far FUN_2de8_0495(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  int local_8;
  
  uVar6 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  iVar3 = (int)DAT_5057_0108;
  if (*(int *)(iVar3 + param_1 * 400 + param_2 * 8 + 6) == 2) {
    iVar4 = 1;
    iVar5 = 0;
    for (local_8 = 1; local_8 < 9; local_8 = local_8 + 1) {
      iVar1 = *(int *)(iVar3 + (*(int *)(iVar4 * 2 + 0x24) + param_1) * 400 +
                       (*(int *)(iVar4 * 2 + 0x10) + param_2) * 8 + 6);
      iVar2 = *(int *)(iVar3 + (*(int *)(*(int *)(iVar4 * 4 + 0x38) * 2 + 0x24) + param_1) * 400 +
                       (*(int *)(*(int *)(iVar4 * 4 + 0x38) * 2 + 0x10) + param_2) * 8 + 6);
      if ((iVar1 == 2) && ((iVar2 == 3 || (iVar2 == 8)))) {
        iVar5 = iVar5 + 1;
      }
      if ((iVar2 == 2) && ((iVar1 == 3 || (iVar1 == 8)))) {
        iVar5 = iVar5 + 1;
      }
      iVar4 = *(int *)(iVar4 * 4 + 0x38);
    }
    if (iVar5 == 4) {
      return 1;
    }
  }
  return 0;
}

