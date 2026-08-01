/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_1089 at 3bd6:1089
 * Census entries: 33E6:1089
 */


bool __cdecl16far FUN_3bd6_1089(undefined4 param_1,undefined4 param_2)

{
  undefined2 uVar1;
  undefined2 in_DX;
  int iVar2;
  undefined2 uVar3;
  bool bVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  bVar4 = *(int *)(iVar2 + 0x10) != 0x80;
  if (bVar4) {
    uVar1 = FUN_1d01_117a(iVar2,uVar3,0x8014,0,*(undefined2 *)((int)param_2 + 0x12),0,0,0x4fe3);
    FUN_141d_26de(10,0,0,iVar2,uVar3,uVar1,in_DX,1,0x2c,0,uVar5,uVar1,in_DX);
  }
  return !bVar4;
}

