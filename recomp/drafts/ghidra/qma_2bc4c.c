/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_380c at 3844:380c
 * Census entries: 3054:380C
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3844_380c(undefined4 param_1)

{
  int iVar1;
  int in_DX;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  if ((*(byte *)(iVar2 + 0x30) & 0x10) == 0) {
    *(byte *)(iVar2 + 0x30) = *(byte *)(iVar2 + 0x30) | 0x10;
    uVar4 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
    uVar5 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar1 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                          *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                          *(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                          *(undefined1 *)((int)DAT_5057_0135 + 0x2c),0x4fe3);
    if (in_DX != 0 || iVar1 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0xb27,0x5ff0);
    }
    *(int *)(iVar2 + 0x24) = *(int *)(iVar2 + 0x24) + 1;
    uVar3 = 1;
  }
  else {
    uVar3 = 0;
  }
  return uVar3;
}

