/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_41f9 at 3f51:41f9
 * Census entries: 3761:41F9
 */


undefined2 __cdecl16far FUN_3f51_41f9(undefined4 param_1,int param_2)

{
  int iVar1;
  undefined2 uVar2;
  
  iVar1 = (int)param_1;
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  if (param_2 == 1) {
    *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) | 1;
    *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) & 0xfb;
    *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) & 0xfd;
  }
  else {
    if (param_2 == 2) {
      *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) | 2;
      *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) & 0xfb;
    }
    else {
      if (param_2 != 4) {
        return 0;
      }
      *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) | 4;
      *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) & 0xfd;
    }
    *(byte *)(iVar1 + 0x2d) = *(byte *)(iVar1 + 0x2d) & 0xfe;
  }
  return 0;
}

