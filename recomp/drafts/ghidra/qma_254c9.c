/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: qma_254c9 at 354c:0009
 * Census entries: 2D5C:0009
 */


undefined2 qma_254c9(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  long lVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 in_DX;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  
  uVar8 = 0x4fe3;
  uVar7 = (undefined2)((ulong)param_3 >> 0x10);
  iVar6 = (int)param_3;
  iVar2 = FUN_141d_2521((int)param_2,param_2._2_2_,0xa5,0,*(undefined2 *)(iVar6 + 0x12),0x405,0x8e,
                        0x4fe3);
  *(undefined2 *)(iVar2 + 0xc) = 1;
  uVar5 = in_DX;
  uVar3 = FUN_31b3_00f9(0xa5,0,5,0x40b,0x83);
  FUN_31b3_01cb(iVar2,in_DX,uVar3,uVar5,uVar8,uVar3);
  lVar1 = (ulong)*(uint *)(iVar6 + 0x12) * 10;
  uVar3 = (undefined2)((ulong)lVar1 >> 0x10);
  FUN_141d_26de(0,(int)param_2,param_2._2_2_,0,0,iVar2,in_DX,(int)lVar1,0x8e,0);
  iVar4 = FUN_31b3_00f9(0xa5,0,1,0x40e,0);
  uVar5 = uVar3;
  FUN_31b3_01cb(iVar2,in_DX,iVar4,uVar3);
  *(undefined2 *)(iVar4 + 0xc) = 1;
  iVar4 = FUN_31b3_00f9(0xa5,0,*(undefined2 *)(iVar6 + 0x12),0x408,0);
  FUN_31b3_01cb(iVar2,in_DX,iVar4,uVar3);
  *(undefined2 *)(iVar4 + 0xc) = 1;
  iVar4 = *(int *)(iVar6 + 0x12) % 3;
  uVar5 = FUN_31b3_00f9(0xa5,0,*(int *)(iVar6 + 0x12) / 3 + 1,0x409,0);
  FUN_31b3_01cb(iVar2,in_DX,uVar5,iVar4,uVar8,uVar5,iVar4);
  FUN_31b3_0229(0x2b,*(undefined1 *)((int)param_2 + 0x2b),*(undefined1 *)((int)param_2 + 0x2c));
  return 0;
}

