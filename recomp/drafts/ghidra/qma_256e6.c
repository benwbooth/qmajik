/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0226 at 354c:0226
 * Census entries: 2D5C:0226
 */


undefined2 __cdecl16far FUN_354c_0226(undefined2 param_1,undefined2 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined2 in_DX;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = (undefined2)((ulong)param_3 >> 0x10);
  iVar4 = (int)param_3;
  iVar1 = FUN_141d_2597(param_1,param_2,0x80,0,*(undefined2 *)(iVar4 + 0x12),0x3ec,0x7d,0x4fe3);
  *(undefined2 *)(iVar1 + 0xc) = 1;
  iVar3 = -*(int *)(iVar4 + 0x12) % 5;
  iVar2 = FUN_31b3_00f9(0x80,0,-*(int *)(iVar4 + 0x12) / 5 + -1,0x406,0);
  FUN_31b3_01cb(iVar1,in_DX,iVar2,iVar3);
  *(undefined2 *)(iVar2 + 0xc) = 1;
  iVar1 = *(int *)(iVar4 + 0x12) * -5;
  iVar4 = iVar1 % 5;
  uVar5 = FUN_31b3_00f9(0x80,0,iVar1 / 5 + -1,0x410,0);
  FUN_31b3_01cb(iVar2,iVar3,uVar5,iVar4);
  return 0;
}

