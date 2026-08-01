/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_105e at 3f51:105e
 * Census entries: 3761:105E
 */


bool FUN_3f51_105e(undefined2 param_1,undefined4 param_2,undefined2 param_3)

{
  undefined2 uVar1;
  undefined2 in_DX;
  int iVar2;
  undefined2 uVar3;
  bool bVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  uVar3 = (undefined2)((ulong)param_2 >> 0x10);
  iVar2 = (int)param_2;
  bVar4 = (*(byte *)(iVar2 + 0x2d) & 0x80) == 0;
  if (bVar4) {
    uVar1 = FUN_31b3_00f9(param_3,0,*(undefined1 *)(iVar2 + 0x28),0,0,0x4fe3);
    func_0x0004fc35(0x31b3,iVar2,uVar3,uVar1,in_DX,uVar5,uVar1,in_DX);
    FUN_437f_0767(uVar1,in_DX);
  }
  return !bVar4;
}

