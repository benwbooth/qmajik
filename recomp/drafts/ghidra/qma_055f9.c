/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_1429 at 141d:1429
 * Census entries: 0C2D:1429
 */


undefined2 __cdecl16far FUN_141d_1429(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  if ((*(byte *)(iVar2 + 0x2d) & 2) == 0) {
    if (*(int *)(iVar2 + 0x10) == 0 && *(int *)(iVar2 + 0x12) == 0) {
      FUN_141d_0abb(iVar2,uVar3,0x4fe3);
    }
    uVar3 = FUN_1f48_23af(iVar2,uVar3);
  }
  else {
    FUN_141d_0abb(iVar2,uVar3,0x4fe3);
    iVar1 = FUN_3bd6_2237(iVar2,uVar3);
    *(int *)(iVar2 + 0x24) = *(int *)(iVar2 + 0x24) + iVar1;
    uVar3 = 0;
  }
  return uVar3;
}

