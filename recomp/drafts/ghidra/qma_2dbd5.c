/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_1e75 at 3bd6:1e75
 * Census entries: 33E6:1E75
 */


undefined2 __cdecl16far FUN_3bd6_1e75(undefined4 param_1,int param_2,uint param_3)

{
  byte *pbVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  int iVar9;
  uint uVar10;
  undefined2 uVar11;
  
  iVar2 = FUN_174e_2374(param_2,param_3,0x4fe3);
  if (iVar2 != 0) {
    uVar11 = (undefined2)((ulong)param_1 >> 0x10);
    iVar9 = (int)param_1;
    uVar10 = *(uint *)(iVar9 + 8) & 0x7fff;
    iVar2 = *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 6);
    if ((iVar2 != 3) && (iVar2 != 8)) {
      if (*(int *)(uVar10 * 0x21 + 0x11) == 0) {
        uVar3 = 0;
      }
      else {
        uVar3 = 0x3f1;
      }
      uVar6 = (undefined2)((ulong)uVar10 * 0x21 >> 0x10);
      iVar2 = FUN_31b3_00f9(*(undefined2 *)((int)((ulong)uVar10 * 0x21) + 0x15),
                            *(undefined2 *)(uVar10 * 0x21 + 0xb),*(undefined2 *)(iVar9 + 0x12),uVar3
                            ,*(undefined2 *)(uVar10 * 0x21 + 0x11));
      *(uint *)(iVar2 + 0xc) = *(uint *)(iVar2 + 0xc) | 1;
      uVar3 = uVar6;
      iVar4 = FUN_31b3_00f9(0x47,0,param_2 << 8 | param_3,0,0);
      uVar7 = uVar3;
      FUN_31b3_01cb(iVar2,uVar6,iVar4,uVar3);
      *(uint *)(iVar4 + 0xc) = *(uint *)(iVar4 + 0xc) | 1;
      iVar5 = FUN_31b3_00f9(0x46,0,0x23,0x413,0);
      uVar8 = uVar7;
      FUN_31b3_01cb(iVar4,uVar3,iVar5,uVar7);
      *(uint *)(iVar5 + 0xc) = *(uint *)(iVar5 + 0xc) | 1;
      uVar11 = FUN_31b3_00f9(0x45c,0,*(undefined2 *)(iVar9 + 0x12),0,0);
      FUN_31b3_01cb(iVar5,uVar7,uVar11,uVar8);
      FUN_1af5_019e(param_2,param_3,iVar2,uVar6);
      pbVar1 = (byte *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2 + 1);
      *pbVar1 = *pbVar1 | 1;
      FUN_141d_26de(0x14,0,0,0,0,iVar2,uVar6,0x14,0x98,0);
    }
  }
  return 0;
}

