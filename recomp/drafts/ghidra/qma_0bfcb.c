/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_107b at 1af5:107b
 * Census entries: 1305:107B
 */


undefined2 __cdecl16far FUN_1af5_107b(undefined4 param_1)

{
  byte *pbVar1;
  byte bVar2;
  byte bVar3;
  int *piVar4;
  undefined2 *puVar5;
  undefined4 uVar6;
  uint uVar7;
  uint uVar8;
  int iVar9;
  int iVar10;
  undefined2 *puVar11;
  int iVar12;
  undefined2 uVar13;
  undefined2 uVar14;
  
  iVar12 = (int)((ulong)param_1 >> 0x10);
  iVar10 = (int)param_1;
  bVar2 = *(byte *)(iVar10 + 0x2b);
  uVar7 = (uint)bVar2;
  bVar3 = *(byte *)(iVar10 + 0x2c);
  uVar8 = (uint)bVar3;
  pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)(iVar10 + 0x2b) * 100 +
                    (uint)*(byte *)(iVar10 + 0x2c) * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  FUN_141d_32ee(iVar10,iVar12,0x3ee,0x4fe3);
  if (*(int *)(iVar10 + 0x1c) != 0 || *(int *)(iVar10 + 0x1e) != 0) {
    piVar4 = (int *)*(undefined4 *)(iVar10 + 0x1c);
    if (*piVar4 != 0 || ((int *)piVar4)[1] != 0) {
      *(byte *)((int)*(undefined4 *)*(undefined4 *)(iVar10 + 0x1c) + 0xd) = bVar2;
      *(byte *)((int)*(undefined4 *)*(undefined4 *)(iVar10 + 0x1c) + 0xe) = bVar3;
      puVar5 = (undefined2 *)*(undefined4 *)(iVar10 + 0x1c);
      FUN_141d_3223(*puVar5,((undefined2 *)puVar5)[1],0x3ee);
    }
    uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar10 + 0x1c) >> 0x10);
    iVar9 = (int)*(undefined4 *)(iVar10 + 0x1c);
    if (*(int *)(iVar9 + 4) != 0 || *(int *)(iVar9 + 6) != 0) {
      piVar4 = (int *)*(undefined4 *)(iVar10 + 0x1c);
      uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar10 + 0x1c) >> 0x10);
      iVar9 = (int)*(undefined4 *)(iVar10 + 0x1c);
      if ((((int *)piVar4)[1] != *(int *)(iVar9 + 6)) || (*piVar4 != *(int *)(iVar9 + 4))) {
        uVar6 = *(undefined4 *)((int)*(undefined4 *)(iVar10 + 0x1c) + 4);
        *(byte *)((int)uVar6 + 0xd) = bVar2;
        uVar6 = *(undefined4 *)((int)*(undefined4 *)(iVar10 + 0x1c) + 4);
        *(byte *)((int)uVar6 + 0xe) = bVar3;
        uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar10 + 0x1c) >> 0x10);
        iVar9 = (int)*(undefined4 *)(iVar10 + 0x1c);
        FUN_141d_3223(*(undefined2 *)(iVar9 + 4),*(undefined2 *)(iVar9 + 6),0x3ee);
      }
    }
  }
  uVar13 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  uVar14 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
  uVar6 = *(undefined4 *)
           ((int)DAT_50ac_000e +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar10 + 0x2b) * 400 +
                    (uint)*(byte *)(iVar10 + 0x2c) * 8 + 2) * 4);
  if (((int)((ulong)uVar6 >> 0x10) == iVar12) && ((int)uVar6 == iVar10)) {
    puVar11 = (undefined2 *)
              ((int)DAT_50ac_000e +
              *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar10 + 0x2b) * 400 +
                       (uint)*(byte *)(iVar10 + 0x2c) * 8 + 2) * 4);
    puVar11[1] = 0;
    *puVar11 = 0;
    *(undefined2 *)
     ((int)DAT_5057_0108 + (uint)*(byte *)(iVar10 + 0x2b) * 400 + (uint)*(byte *)(iVar10 + 0x2c) * 8
     + 2) = 0;
    *(undefined1 *)(iVar10 + 0x2b) = 0;
    *(undefined1 *)(iVar10 + 0x2c) = 0;
    if (DAT_5057_006c != 0) {
      if ((DAT_5057_0145 == iVar12) && (DAT_5057_0143 == iVar10)) {
        *(byte *)(iVar10 + 0x2b) = bVar2;
        *(byte *)(iVar10 + 0x2c) = bVar3;
      }
      iVar9 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,uVar7,uVar8);
      if ((iVar9 != 0) && (iVar9 = FUN_141d_1a33(uVar7,uVar8), iVar9 != 0)) {
        iVar9 = FUN_1d01_0eef(uVar7,uVar8);
        *(undefined1 *)((int)DAT_5057_013b + uVar7 * 100 + uVar8 * 2) = (char)iVar9;
        FUN_1000_16bc(((uVar7 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((uVar8 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
        FUN_1000_11c6(((uVar7 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((uVar8 - DAT_5057_0116) + 1) * DAT_6194_09a3);
        DAT_5057_0060 = (char)iVar9;
        FUN_4625_0d4c(iVar9 >> 8,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
        pbVar1 = (byte *)((int)DAT_5057_013b + uVar7 * 100 + uVar8 * 2 + 1);
        *pbVar1 = *pbVar1 & 0xfe;
      }
      if ((DAT_5057_0145 == iVar12) && (DAT_5057_0143 == iVar10)) {
        *(undefined1 *)(iVar10 + 0x2b) = 0;
        *(undefined1 *)(iVar10 + 0x2c) = 0;
      }
    }
  }
  else {
    FUN_174e_061e(0x141d,0x24,(char *)s_long_knife_50ae_43f6 + 6);
  }
  return 0;
}

