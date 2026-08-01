/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1663 at 1af5:1663
 * Census entries: 1305:1663
 */


undefined2 __cdecl16far FUN_1af5_1663(int param_1,int param_2,int param_3,int param_4)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  
  iVar1 = *(int *)(param_3 * 2 + 0x24) * 2;
  iVar2 = *(int *)(param_3 * 2 + 0x10) * 2;
  iVar4 = (int)DAT_5057_0108;
  uVar3 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (((((((param_3 == 9) || (param_3 == 7)) || (param_3 == 3)) || (param_3 == 1)) &&
       ((((((*(int *)(iVar4 + (param_1 + -1) * 400 + (param_2 + iVar2) * 8 + 6) == param_4 ||
            (*(int *)(iVar4 + param_1 * 400 + (param_2 + iVar2) * 8 + 6) == param_4)) ||
           ((*(int *)(iVar4 + (param_1 + 1) * 400 + (param_2 + iVar2) * 8 + 6) == param_4 ||
            ((*(int *)(iVar4 + (param_1 + -1) * 400 + (param_2 + iVar2) * 8 + 6) == 8 ||
             (*(int *)(iVar4 + param_1 * 400 + (param_2 + iVar2) * 8 + 6) == 8)))))) ||
          (*(int *)(iVar4 + (param_1 + 1) * 400 + (param_2 + iVar2) * 8 + 6) == 8)) ||
         (((*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + -1) * 8 + 6) == param_4 ||
           (*(int *)(iVar4 + (param_1 + iVar1) * 400 + param_2 * 8 + 6) == param_4)) ||
          (*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + 1) * 8 + 6) == param_4)))) ||
        (((*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + -1) * 8 + 6) == 8 ||
          (*(int *)(iVar4 + (param_1 + iVar1) * 400 + param_2 * 8 + 6) == 8)) ||
         (*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + 1) * 8 + 6) == 8)))))) ||
      (((param_3 == 8 || (param_3 == 2)) &&
       ((*(int *)(iVar4 + (param_1 + -1) * 400 + (param_2 + iVar2) * 8 + 6) == param_4 ||
        ((((*(int *)(iVar4 + param_1 * 400 + (param_2 + iVar2) * 8 + 6) == param_4 ||
           (*(int *)(iVar4 + (param_1 + 1) * 400 + (param_2 + iVar2) * 8 + 6) == param_4)) ||
          (*(int *)(iVar4 + (param_1 + -1) * 400 + (param_2 + iVar2) * 8 + 6) == 8)) ||
         ((*(int *)(iVar4 + param_1 * 400 + (param_2 + iVar2) * 8 + 6) == 8 ||
          (*(int *)(iVar4 + (param_1 + 1) * 400 + (param_2 + iVar2) * 8 + 6) == 8)))))))))) ||
     (((param_3 == 6 || (param_3 == 4)) &&
      (((*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + -1) * 8 + 6) == param_4 ||
        (*(int *)(iVar4 + (param_1 + iVar1) * 400 + param_2 * 8 + 6) == param_4)) ||
       ((*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + 1) * 8 + 6) == param_4 ||
        (((*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + -1) * 8 + 6) == 8 ||
          (*(int *)(iVar4 + (param_1 + iVar1) * 400 + param_2 * 8 + 6) == 8)) ||
         (*(int *)(iVar4 + (param_1 + iVar1) * 400 + (param_2 + 1) * 8 + 6) == 8)))))))))) {
    uVar3 = 1;
  }
  else {
    uVar3 = 0;
  }
  return uVar3;
}

