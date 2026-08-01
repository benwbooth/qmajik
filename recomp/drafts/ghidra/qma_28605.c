/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_01c5 at 3844:01c5
 * Census entries: 3054:01C5
 */


undefined2 __cdecl16far FUN_3844_01c5(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  uint uVar1;
  undefined2 uVar2;
  uint in_DX;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  uVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),0x89,0x4fe3);
  in_DX = in_DX | uVar1;
  if (in_DX == 0) {
    if (*(int *)(iVar3 + 0x10) == 0 && *(int *)(iVar3 + 0x12) == 0) {
      uVar4 = 0;
    }
    else {
      uVar2 = FUN_141d_2521(iVar3,uVar4,0x1a,0,0,0x414,0xa6);
      FUN_2bbc_1870(iVar3,uVar4,uVar2,in_DX);
      uVar4 = 1;
    }
  }
  else {
    uVar4 = FUN_3844_06c1(iVar3,uVar4,param_2,param_3);
  }
  return uVar4;
}

