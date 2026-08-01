/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_24fc at 3f51:24fc
 * Census entries: 3761:24FC
 */


/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3f51_24fc(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uVar2;
  bool bVar3;
  uint uVar4;
  int iVar5;
  undefined2 uVar6;
  int iVar7;
  int iVar8;
  uint uVar9;
  uint uVar10;
  int iVar11;
  int iVar12;
  uint uVar13;
  int iVar14;
  int local_e;
  
  uVar13 = (uint)((ulong)param_1 >> 0x10);
  iVar11 = (int)param_1;
  uVar9 = *(uint *)(iVar11 + 0x12);
  if ((uVar9 == uVar13) && (*(int *)(iVar11 + 0x10) == iVar11)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x399,0x60d9);
  }
  if (*(int *)(iVar11 + 0x10) == 0 && *(int *)(iVar11 + 0x12) == 0) {
    return 1;
  }
  uVar4 = FUN_141d_2648(*(undefined2 *)(iVar11 + 8),*(undefined2 *)(iVar11 + 10),0x89,0x4fe3);
  uVar9 = uVar9 | uVar4;
  if (uVar9 != 0) {
    do {
      iVar5 = FUN_174e_0573(9);
    } while (iVar5 == 5);
    uVar6 = FUN_227b_0c00(iVar11,uVar13,iVar5);
    return uVar6;
  }
  iVar14 = (int)((ulong)*(undefined4 *)(iVar11 + 0x10) >> 0x10);
  iVar5 = (int)*(undefined4 *)(iVar11 + 0x10);
  bVar3 = false;
  uVar4 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x1a);
  uVar10 = uVar9 | uVar4;
  if (uVar10 != 0) {
    FUN_141d_2a22(iVar5,iVar14,uVar4,uVar9);
  }
  if (((*(byte *)(iVar11 + 0x2d) & 0x20) == 0) ||
     (((*(byte *)(iVar11 + 0x2d) & 0x20) != 0 && ((*(byte *)(iVar5 + 0x2d) & 0x40) != 0)))) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xe3,0x60d9);
    uVar6 = FUN_1f48_005f(iVar11,uVar13);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,uVar10);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xe6,0x60d9);
  }
  else {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x39d,0x60d9);
  }
  iVar12 = 0;
  if ((*(byte *)(iVar5 + 0x2d) & 0x80) != 0) {
    return 1;
  }
  iVar7 = FUN_44f9_00dd(iVar11,uVar13,iVar5,iVar14);
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  if (iVar7 == 0) {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3a1,0x60d9);
    iVar7 = (*(uint *)((int)param_2 + 8) & 0x7fff) * 0x21;
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar7 + 5),*(undefined2 *)(iVar7 + 7));
  }
  else {
    FUN_4625_1249(1);
    if (((*(byte *)(iVar5 + 0x2d) & 4) != 0) || ((*(byte *)(iVar5 + 0x2d) & 2) != 0)) {
      FUN_3f51_41f9(iVar5,iVar14,1);
      *(int *)(iVar5 + 0x24) = DAT_5057_011e + 1;
      bVar3 = true;
    }
    iVar12 = (*(uint *)((int)param_2 + 8) & 0x7fff) * 0x21;
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar12 + 5),*(undefined2 *)(iVar12 + 7));
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xce,0x60d9);
    iVar12 = FUN_3bd6_2296(iVar11,uVar13,0x409,
                           *(undefined1 *)((int)*(undefined4 *)(iVar11 + 0x14) + 0xd));
  }
  iVar7 = DAT_5057_0145;
  if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar5)) {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd7,0x60d9);
  }
  else {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xe2,0x60d9);
    uVar6 = FUN_1f48_005f(iVar5,iVar14);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,iVar7);
  }
  uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
  iVar8 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                        *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar11 + 0x2b),
                        *(undefined1 *)(iVar11 + 0x2c));
  if (iVar7 != 0 || iVar8 != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  if (iVar12 != 0) {
    iVar12 = FUN_2721_419a(iVar5,iVar14,iVar12);
    local_e = FUN_3bd6_14fc(iVar5,iVar14,0x1d);
    if ((DAT_5057_0145 != iVar14) || (DAT_5057_0143 != iVar5)) {
      local_e = local_e * 3;
    }
    if (0x5a < local_e) {
      local_e = 0x5a;
    }
    iVar12 = iVar12 - (iVar12 * local_e) / 100;
    iVar7 = FUN_3bd6_2296(iVar5,iVar14,0x40a,
                          *(undefined1 *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x1b));
    if (0x5a < iVar7) {
      iVar7 = 0x5a;
    }
    piVar1 = (int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10);
    *piVar1 = *piVar1 - (iVar12 - (iVar12 * iVar7) / 100);
    if (*(int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0xe) <
        *(int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10)) {
      *(undefined2 *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10) =
           *(undefined2 *)((int)*(undefined4 *)(iVar5 + 0x14) + 0xe);
    }
    if (*(int *)(iVar5 + 0xc) == 0 && *(int *)(iVar5 + 0xe) == 0) {
      if ((DAT_5057_0145 != iVar14) || (DAT_5057_0143 != iVar5)) goto LAB_3f51_292b;
    }
    if (bVar3) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x3ab,0x60d9);
    }
  }
LAB_3f51_292b:
  iVar12 = FUN_44f9_04ea(iVar11,uVar13);
  if (iVar12 != 0) {
    iVar7 = FUN_3bd6_2237(iVar11,uVar13);
    *(int *)(iVar11 + 0x24) = *(int *)(iVar11 + 0x24) + iVar7 / iVar12 + 1;
    uVar2 = *(undefined4 *)((int)*(undefined4 *)(iVar11 + 0x10) + 0x14);
    if (*(int *)((int)uVar2 + 0x10) < 0) {
      FUN_1f48_1a4b(iVar5,iVar14);
    }
    return 1;
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x3c8,0x60d9);
}

