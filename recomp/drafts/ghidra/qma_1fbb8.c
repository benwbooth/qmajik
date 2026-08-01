/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_1d38 at 2de8:1d38
 * Census entries: 25F8:1D38
 */


undefined2 __cdecl16far FUN_2de8_1d38(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  char cVar2;
  undefined2 *puVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  int *piVar9;
  uint uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined2 local_6;
  
  uVar13 = 0x2de8;
  uVar11 = (undefined2)((ulong)param_1 >> 0x10);
  iVar7 = (int)param_1;
  if (*(int *)(iVar7 + 0x10) == 0x80) {
    local_6 = 0;
  }
  else {
    uVar4 = (uint)*(byte *)(iVar7 + 0xd);
    uVar5 = (uint)*(byte *)(iVar7 + 0xe);
    uVar12 = (undefined2)((ulong)param_2 >> 0x10);
    iVar8 = (int)param_2;
    cVar2 = *(char *)((*(uint *)(iVar8 + 8) & 0x7fff) * 0x21 + 4);
    uVar10 = *(uint *)(iVar8 + 8) & 0x7fff;
    local_6 = 0;
    if (cVar2 != '\0') {
      uVar13 = 0x141d;
      iVar6 = FUN_141d_1a33(uVar4,uVar5,0x4fe3);
      if (iVar6 != 0) {
        uVar13 = 0x141d;
        iVar6 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,uVar4,uVar5);
        if (iVar6 != 0) {
          FUN_1000_11c6((((uint)*(byte *)(iVar7 + 0xd) - DAT_5057_0114) + 1) * DAT_6194_098b,
                        (((uint)*(byte *)(iVar7 + 0xe) - DAT_5057_0116) + 1) * DAT_6194_09a3);
          uVar13 = 0x4625;
          DAT_5057_0060 = cVar2;
          FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
          *(char *)((int)DAT_5057_013b + (uint)*(byte *)(iVar7 + 0xd) * 100 +
                   (uint)*(byte *)(iVar7 + 0xe) * 2) = DAT_5057_0060;
          pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)(iVar7 + 0xd) * 100 +
                            (uint)*(byte *)(iVar7 + 0xe) * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
        }
      }
    }
    if (*(int *)(uVar10 * 0x21 + 0x11) != 0) {
      uVar11 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar9 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + uVar4 * 400 + uVar5 * 8 + 2) * 4);
      iVar7 = piVar9[1];
      iVar6 = *piVar9;
      if (iVar7 != 0 || iVar6 != 0) {
        puVar3 = (undefined2 *)(*(int *)(uVar10 * 0x21 + 0x11) * 4 + 0x16d1);
        local_6 = (*(code *)*puVar3)(uVar13,iVar6,iVar7,iVar8,uVar12);
      }
    }
    if (*(int *)(uVar10 * 0x21 + 0xf) != 0) {
      uVar11 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar9 = (int *)((int)DAT_50ac_000a +
                      *(int *)((int)DAT_5057_0108 + uVar4 * 400 + uVar5 * 8) * 4);
      iVar7 = piVar9[1];
      iVar6 = *piVar9;
      if (iVar7 != 0 || iVar6 != 0) {
        puVar3 = (undefined2 *)(*(int *)(uVar10 * 0x21 + 0xf) * 4 + 0x16d1);
        local_6 = (*(code *)*puVar3)(uVar13,iVar6,iVar7,iVar8,uVar12);
      }
    }
    if (*(int *)(uVar10 * 0x21 + 0x13) != 0) {
      puVar3 = (undefined2 *)(*(int *)(uVar10 * 0x21 + 0x13) * 4 + 0x16d1);
      local_6 = (*(code *)*puVar3)(uVar13,iVar8,uVar12,uVar4,uVar5);
    }
  }
  return local_6;
}

