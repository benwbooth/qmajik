/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2991 at 141d:2991
 * Census entries: 0C2D:2991
 */


uint __cdecl16far FUN_141d_2991(undefined4 param_1)

{
  int iVar1;
  uint uVar2;
  undefined2 uVar3;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  uVar2 = (uint)(*(int *)(iVar1 + 0x16) != 0 || *(int *)(iVar1 + 0x18) != 0);
  if (*(int *)(iVar1 + 0x12) != 0 || *(int *)(iVar1 + 0x14) != 0) {
    uVar2 = uVar2 | 0x10;
  }
  if (*(int *)(iVar1 + 0xe) != 0 || *(int *)(iVar1 + 0x10) != 0) {
    uVar2 = uVar2 | 0x100;
  }
  if (*(int *)(iVar1 + 0x1a) != 0) {
    uVar2 = uVar2 | 0x200;
  }
  return uVar2;
}

