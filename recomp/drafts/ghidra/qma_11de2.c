/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_2962 at 1f48:2962
 * Census entries: 1758:2962
 */


undefined2 __cdecl16far FUN_1f48_2962(undefined4 param_1,int param_2)

{
  byte bVar1;
  undefined4 uVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  int iVar8;
  int iVar9;
  int iVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  
  uVar12 = 0x4fe3;
  uVar11 = (undefined2)((ulong)param_1 >> 0x10);
  iVar9 = (int)param_1;
  uVar2 = *(undefined4 *)((uint)*(byte *)(iVar9 + 0x27) * 0xc + 0x3144);
  uVar7 = (undefined2)((ulong)uVar2 >> 0x10);
  iVar8 = (int)uVar2 + (uint)*(byte *)(iVar9 + 0x26) * 0x32;
  if ((*(uint *)(iVar8 + 0x2e) & 2) != 0) {
    FUN_2de8_1a2b(iVar9,uVar11,0x3498,(char *)s_crow_feather_50ae_4919 + 0xc,param_2,0x4fe3);
    iVar4 = FUN_174e_0573(0x14);
    if (iVar4 < 0xb) {
      iVar8 = FUN_174e_0573(100);
      if (iVar8 < param_2 / 5 + 1) {
        iVar4 = FUN_1d01_17b6(2,8,0xffff,param_2,0xffff,0xffff);
      }
      else {
        iVar4 = FUN_1d01_17b6(5,8,0xffff,param_2,0xffff,0xffff);
      }
      if (iVar4 == 0 && iVar8 == 0) {
        return 0;
      }
      piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
      ((int *)piVar3)[1] = iVar8;
      *piVar3 = iVar4;
      return 0;
    }
  }
  iVar4 = FUN_174e_0573(100);
  if (iVar4 < 0x33) {
    iVar4 = FUN_174e_0573(100);
    if (iVar4 < param_2 / 5 + 1) {
      iVar5 = FUN_1d01_17b6(2,0xffff,0xffff,param_2,0xffff,0xffff);
    }
    else {
      iVar5 = FUN_1d01_17b6(5,0xffff,0xffff,param_2,0xffff,0xffff);
    }
    if (iVar5 != 0 || iVar4 != 0) {
      uVar2 = *(undefined4 *)((uint)*(byte *)(iVar5 + 0x13) * 4 + 0x4187);
      uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)(iVar5 + 0x12) * 0xb + 5);
      bVar1 = *(byte *)(iVar5 + 0xf);
      piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
      ((int *)piVar3)[1] = iVar4;
      *piVar3 = iVar5;
      if ((*(uint *)((int)uVar2 + (uint)bVar1 * 0x21 + 0x1d) & 0x800) != 0) {
        uVar6 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
        iVar10 = (int)*(undefined4 *)(iVar9 + 0x1c);
        *(int *)(iVar10 + 6) = iVar4;
        *(int *)(iVar10 + 4) = iVar5;
      }
    }
  }
  if ((*(uint *)(iVar8 + 0x2e) & 8) != 0) {
    iVar4 = param_2 % 3;
    uVar6 = FUN_1d01_1f9f(1,param_2 / 3 + 1);
    FUN_227b_3935(iVar9,uVar11,uVar6,iVar4,uVar12,uVar6,iVar4);
    *(undefined1 *)(iVar9 + 0x28) = (undefined1)param_2;
  }
  if ((*(uint *)(iVar8 + 0x2e) & 0x10) != 0) {
    iVar8 = param_2 % 3;
    uVar7 = FUN_1d01_1f9f(2,param_2 / 3 + 1);
    FUN_227b_3935(iVar9,uVar11,uVar7,iVar8,uVar12,uVar7,iVar8);
    *(undefined1 *)(iVar9 + 0x28) = (undefined1)param_2;
  }
  return 0;
}

