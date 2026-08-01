/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_0725 at 3f51:0725
 * Census entries: 3761:0725
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3f51_0725(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  undefined2 *puVar2;
  undefined4 *puVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  uint uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  int *piVar12;
  int iVar13;
  uint unaff_SI;
  int unaff_DI;
  int iVar14;
  undefined2 uVar15;
  undefined4 *local_12;
  int iStack_10;
  undefined4 local_e;
  undefined2 local_4;
  
  uVar15 = 0x4fe3;
  iVar14 = (int)((ulong)param_1 >> 0x10);
  iVar13 = (int)param_1;
  iVar7 = (int)param_2;
  uVar8 = (undefined2)((ulong)param_2 >> 0x10);
  if (((*(byte *)(iVar13 + 0x2d) & 0x80) != 0) || (*(int *)(iVar7 + 0xc) == 0x80)) {
    uVar4 = 1;
code_r0x000300fc:
    FUN_1000_11c6(((unaff_SI - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((unaff_DI - *(int *)&DAT_4fe3_0116) + 1) * DAT_6194_09a3);
    DAT_5057_0060 = local_e._1_1_;
    FUN_4625_0d4c(DAT_6194_0999,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
    *(undefined1 *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2) = DAT_5057_0060;
    pbVar1 = (byte *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    if (*(int *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0x11) != 0) {
      uVar15 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar12 = (int *)((int)DAT_50ac_000e +
                       *(int *)((int)DAT_5057_0108 + unaff_SI * 400 + unaff_DI * 8 + 2) * 4);
      iVar13 = piVar12[1];
      iVar14 = *piVar12;
      if (iVar13 != 0 || iVar14 != 0) {
        puVar2 = (undefined2 *)
                 (*(int *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0x11) * 4 + 0x16d1);
        local_4 = (*(code *)*puVar2)(0x4625,iVar14,iVar13,iVar7,uVar8);
      }
    }
    if (*(int *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0xf) != 0) {
      uVar15 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar12 = (int *)((int)DAT_50ac_000a +
                       *(int *)((int)DAT_5057_0108 + unaff_SI * 400 + unaff_DI * 8) * 4);
      iVar13 = piVar12[1];
      iVar14 = *piVar12;
      if (iVar13 != 0 || iVar14 != 0) {
        puVar2 = (undefined2 *)(*(int *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0xf) * 4 + 0x16d1)
        ;
        local_4 = (*(code *)*puVar2)(0x4625,iVar14,iVar13,iVar7,uVar8);
      }
    }
    if (*(int *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0x13) != 0) {
      puVar2 = (undefined2 *)(*(int *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0x13) * 4 + 0x16d1);
      local_4 = (*(code *)*puVar2)(0x4625,iVar7,uVar8,unaff_SI);
    }
    pbVar1 = (byte *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2 + 1);
    *pbVar1 = *pbVar1 & 0xfd;
    return local_4;
  }
  unaff_SI = *(uint *)(iVar7 + 8) & 0x7fff;
  local_e = 0;
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x1000) != 0) {
    uVar9 = (uint)((ulong)unaff_SI * 0x21 >> 0x10);
    iVar5 = iVar13;
    uVar4 = FUN_141d_2648(*(undefined2 *)(iVar13 + 8),*(undefined2 *)(iVar13 + 10),
                          *(undefined2 *)((int)((ulong)unaff_SI * 0x21) + 0x15),0x4fe3);
    local_e = CONCAT22(uVar9,uVar4);
    uVar4 = uVar4 | uVar9;
    if (uVar4 != 0) {
      ((char *)s_broad_sword_50ae_43a2 + 5)[iVar5 + unaff_SI] =
           ((char *)s_broad_sword_50ae_43a2 + 5)[iVar5 + unaff_SI] + (char)((uint)iVar5 >> 8);
      goto code_r0x000300fc;
    }
  }
  puVar3 = DAT_5057_013f;
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x200) != 0) {
    while( true ) {
      local_12 = (undefined4 *)puVar3;
      iStack_10 = (int)((ulong)puVar3 >> 0x10);
      if (local_12 == (undefined4 *)0x0 && iStack_10 == 0) break;
      pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)local_12 + 0x2b) * 100 +
                        (uint)*(byte *)(local_12 + 0xb) * 2 + 1);
      *pbVar1 = *pbVar1 | 1;
      puVar3 = (undefined4 *)*puVar3;
    }
  }
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 2) != 0) {
    uVar10 = (undefined2)((ulong)unaff_SI * 0x21 >> 0x10);
    uVar15 = FUN_141d_2648(*(undefined2 *)(iVar13 + 8),*(undefined2 *)(iVar13 + 10),
                           *(undefined2 *)((int)((ulong)unaff_SI * 0x21) + 0x15),uVar15);
    local_e = CONCAT22(uVar10,uVar15);
  }
  iVar5 = *(int *)(iVar7 + 0x12);
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x40) != 0) {
    iVar5 = iVar5 / 10 + 1;
  }
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x20) != 0) {
    iVar5 = iVar5 << 2;
  }
  if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x80) != 0) {
    iVar5 = -iVar5;
  }
  if ((int)local_e == 0 && local_e._2_2_ == 0) {
    if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x4000) == 0) {
      if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x8000) != 0) {
        *(byte *)(iVar13 + 0x30) = *(byte *)(iVar13 + 0x30) | *(byte *)(unaff_SI * 0x21 + 0x17);
        goto LAB_3f51_0947;
      }
      local_4 = *(undefined2 *)(unaff_SI * 0x21 + 0x17);
    }
    else {
      *(byte *)(iVar13 + 0x2d) = *(byte *)(iVar13 + 0x2d) | *(byte *)(unaff_SI * 0x21 + 0x17);
LAB_3f51_0947:
      local_4 = 0;
    }
    if ((*(uint *)(unaff_SI * 0x21 + 9) & 0x100) == 0) {
      uVar15 = *(undefined2 *)(unaff_SI * 0x21 + 0xb);
    }
    else {
      uVar15 = 0;
    }
    uVar11 = (undefined2)((ulong)unaff_SI * 0x21 >> 0x10);
    iVar6 = FUN_141d_2521(iVar13,iVar14,*(undefined2 *)((int)((ulong)unaff_SI * 0x21) + 0x15),uVar15
                          ,iVar5,local_4,*(undefined2 *)(unaff_SI * 0x21 + 0x1f));
    local_e = CONCAT22(uVar11,iVar6);
    uVar15 = uVar11;
    uVar10 = FUN_31b3_00f9(0x49,0,unaff_SI,0,0);
    FUN_31b3_01cb(iVar6,uVar11,uVar10,uVar15);
    *(uint *)(iVar6 + 0xc) = *(uint *)(iVar6 + 0xc) | 1;
  }
  else {
    *(int *)((int)local_e + 0x12) = *(int *)((int)local_e + 0x12) + iVar5;
  }
  if (((*(uint *)(iVar7 + 0xc) & 8) == 0) && ((*(uint *)(unaff_SI * 0x21 + 9) & 8) == 0)) {
    if ((*(uint *)(unaff_SI * 0x21 + 9) & 2) == 0) {
      FUN_141d_26de(0,iVar13,iVar14,0,0,(int)local_e,local_e._2_2_,
                    *(int *)(unaff_SI * 0x21 + 0x19) * *(int *)(iVar7 + 0x12),0x8e,0);
    }
    else {
      FUN_141d_26de(0,iVar13,iVar14,0,0,(int)local_e,local_e._2_2_,
                    *(int *)(unaff_SI * 0x21 + 0x19) * *(int *)(iVar7 + 0x12),0xae,iVar5);
    }
  }
  if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar13)) {
    if (*(int *)(unaff_SI * 0x21 + 0x1b) != 0 || *(int *)(unaff_SI * 0x21 + 0x1d) != 0) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x131,0x60d9);
LAB_3f51_0bb1:
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(unaff_SI * 0x21 + 0x1b),*(undefined2 *)(unaff_SI * 0x21 + 0x1d))
      ;
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  else {
    uVar4 = (uint)((ulong)unaff_SI * 0x21 >> 0x10);
    iVar7 = (int)((ulong)unaff_SI * 0x21);
    if (*(int *)(iVar7 + 0x1b) != 0 || *(int *)(iVar7 + 0x1d) != 0) {
      uVar9 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                            *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar13 + 0x2b),
                            *(undefined1 *)(iVar13 + 0x2c));
      uVar4 = uVar4 | uVar9;
      if (uVar4 != 0) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xe3,0x60d9);
        uVar8 = FUN_1f48_005f(iVar13,iVar14);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar8,uVar4);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13a,0x60d9);
        goto LAB_3f51_0bb1;
      }
    }
  }
  return 0;
}

