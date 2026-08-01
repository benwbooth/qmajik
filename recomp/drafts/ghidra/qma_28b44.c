/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_0704 at 3844:0704
 * Census entries: 3054:0704
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __cdecl16far FUN_3844_0704(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int in_DX;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  if (*(int *)(iVar4 + 0x10) == 0 && *(int *)(iVar4 + 0x12) == 0) {
    uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar3 = FUN_141d_097d((uint)*(byte *)(iVar4 + 0x2b) -
                          (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b),
                          (uint)*(byte *)(iVar4 + 0x2c) -
                          (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c));
  }
  else {
    iVar1 = FUN_141d_0ea1(*(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x10) + 0x2b),
                          *(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x10) + 0x2c),
                          *(undefined1 *)(iVar4 + 0x2b),*(undefined1 *)(iVar4 + 0x2c),0x4fe3);
    iVar3 = 0;
    if (in_DX != 0 || iVar1 != 0) {
      iVar1 = 1;
      while ((iVar3 = 0, iVar1 < 10 &&
             (((iVar1 == 5 ||
               (iVar3 = FUN_1af5_1b6a((uint)*(byte *)(iVar4 + 0x2b) + *(int *)(iVar1 * 2 + 0x24),
                                      (uint)*(byte *)(iVar4 + 0x2c) + *(int *)(iVar1 * 2 + 0x10)),
               iVar3 == 0)) ||
              (iVar2 = FUN_141d_1128(*(undefined2 *)(iVar4 + 0x10),*(undefined2 *)(iVar4 + 0x12),
                                     (uint)*(byte *)(iVar4 + 0x2b) + *(int *)(iVar1 * 2 + 0x24),
                                     (uint)*(byte *)(iVar4 + 0x2c) + *(int *)(iVar1 * 2 + 0x10)),
              iVar3 = iVar1, iVar2 != 0))))) {
        iVar1 = iVar1 + 1;
      }
    }
    if (iVar3 == 0) {
      iVar3 = FUN_141d_097d((uint)*(byte *)(iVar4 + 0x2b) -
                            (uint)*(byte *)((int)*(undefined4 *)(iVar4 + 0x10) + 0x2b),
                            (uint)*(byte *)(iVar4 + 0x2c) -
                            (uint)*(byte *)((int)*(undefined4 *)(iVar4 + 0x10) + 0x2c));
    }
  }
  FUN_3844_0cde(iVar4,uVar5,iVar3);
  return;
}

