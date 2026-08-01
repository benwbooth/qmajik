/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_1fcc at 2de8:1fcc
 * Census entries: 25F8:1FCC
 */


int FUN_2de8_1fcc(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  byte *pbVar1;
  char cVar2;
  undefined2 *puVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  undefined2 in_DX;
  int iVar8;
  int iVar9;
  int *piVar10;
  undefined2 unaff_SI;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  int iStackY_22;
  int iStackY_1e;
  undefined2 uStack_c;
  int local_6;
  
  uVar13 = 0x2de8;
  uVar11 = (undefined2)((ulong)param_2 >> 0x10);
  iVar8 = (int)param_2;
  if ((*(byte *)(iVar8 + 0x2d) & 0x80) == 0) {
    uVar4 = (uint)*(byte *)(iVar8 + 0x2b);
    uVar5 = (uint)*(byte *)(iVar8 + 0x2c);
    uVar12 = (undefined2)((ulong)param_3 >> 0x10);
    iVar9 = (int)param_3;
    cVar2 = *(char *)((*(uint *)(iVar9 + 8) & 0x7fff) * 0x21 + 4);
    uVar6 = *(uint *)(iVar9 + 8) & 0x7fff;
    local_6 = 0;
    if (cVar2 != '\0') {
      uVar13 = 0x141d;
      iVar7 = FUN_141d_1a33(uVar4,uVar5,0x4fe3);
      if (iVar7 != 0) {
        uVar13 = 0x141d;
        iVar7 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,uVar4,uVar5);
        if (iVar7 != 0) {
          FUN_1000_11c6(((uVar4 - DAT_5057_0114) + 1) * DAT_6194_098b,
                        ((uVar5 - DAT_5057_0116) + 1) * DAT_6194_09a3);
          uVar13 = 0x4625;
          DAT_5057_0060 = cVar2;
          FUN_4625_0d4c(DAT_6194_0999,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
          *(char *)((int)DAT_5057_013b + uVar4 * 100 + uVar5 * 2) = DAT_5057_0060;
          pbVar1 = (byte *)((int)DAT_5057_013b + uVar4 * 100 + uVar5 * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
        }
      }
    }
    if (*(int *)(uVar6 * 0x21 + 0x11) != 0) {
      puVar3 = (undefined2 *)(*(int *)(uVar6 * 0x21 + 0x11) * 4 + 0x16d1);
      local_6 = (*(code *)*puVar3)(uVar13,iVar8,uVar11,iVar9,uVar12);
    }
    if (*(int *)(uVar6 * 0x21 + 0xf) != 0) {
      uVar11 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar10 = (int *)((int)DAT_50ac_000a +
                       *(int *)((int)DAT_5057_0108 + uVar4 * 400 + uVar5 * 8) * 4);
      iVar8 = piVar10[1];
      iVar7 = *piVar10;
      if (iVar8 != 0 || iVar7 != 0) {
        puVar3 = (undefined2 *)(*(int *)(uVar6 * 0x21 + 0xf) * 4 + 0x16d1);
        local_6 = (*(code *)*puVar3)(uVar13,iVar7,iVar8,iVar9,uVar12);
      }
    }
    if (*(int *)(uVar6 * 0x21 + 0x13) != 0) {
      puVar3 = (undefined2 *)(*(int *)(uVar6 * 0x21 + 0x13) * 4 + 0x16d1);
      local_6 = (*(code *)*puVar3)(uVar13,iVar9,uVar12,uVar4,uVar5);
    }
    return local_6;
  }
  *(undefined2 *)(iVar8 + 6) = in_DX;
  *(undefined2 *)(iVar8 + 4) = 0;
  DAT_5057_013f._2_2_ = uStack_c;
  DAT_5057_013f._0_2_ = unaff_SI;
  if (iStackY_1e <= iStackY_22 + 1) {
    return 0;
  }
  return iStackY_22 + 1;
}

