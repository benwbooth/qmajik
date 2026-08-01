/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_2c39 at 3844:2c39
 * Census entries: 3054:2C39
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3844_2c39(undefined4 param_1)

{
  int *piVar1;
  int iVar2;
  uint uVar3;
  char *pcVar4;
  int iVar5;
  undefined2 *puVar6;
  int iVar7;
  undefined2 uVar8;
  uint uVar9;
  uint uVar10;
  
  uVar8 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
  if ((*(int *)((int)DAT_5057_0135 + 0xc) != 0 || *(int *)((int)DAT_5057_0135 + 0xe) != 0) ||
     (iVar2 = FUN_174e_0573(0x14,0x4fe3), iVar2 < 0xb)) {
    return 0;
  }
  uVar9 = (uint)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar8 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
  puVar6 = (undefined2 *)
           ((int)DAT_50ac_0012 +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar5 + 0x2b) * 400 +
                    (uint)*(byte *)(iVar5 + 0x2c) * 8 + 4) * 4);
  iVar2 = FUN_141d_2648(*puVar6,puVar6[1],0x98);
  if (pcVar4 != (char *)0x0 || iVar2 != 0) {
    return 0;
  }
  uVar10 = DAT_5057_0145;
  if ((DAT_5057_0145 == uVar9) && (DAT_5057_0143 == iVar5)) {
    if ((DAT_5057_0135._2_2_ != DAT_5057_0145) ||
       (uVar10 = DAT_5057_0135._2_2_, (int)DAT_5057_0135 != DAT_5057_0143)) {
      uVar9 = DAT_5057_0135._2_2_;
      FUN_4625_1249(0x10);
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9e9,0x5ff0);
      uVar8 = FUN_1f48_005f((int)DAT_5057_0135,DAT_5057_0135._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar8,uVar9);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9f5,0x5ff0);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  if ((*(byte *)(iVar5 + 0x2d) & 2) != 0) {
    FUN_3f51_41f9(iVar5,uVar9,1);
    uVar8 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    uVar3 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                          *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar5 + 0x2b),
                          *(undefined1 *)(iVar5 + 0x2c));
    uVar10 = uVar10 | uVar3;
    if (uVar10 != 0) {
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x125,0x5ff0);
      uVar8 = FUN_1f48_005f(iVar5,uVar9);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar8,uVar10);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9fe,0x5ff0);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
      return 1;
    }
  }
  if ((*(byte *)(iVar5 + 0x30) & 1) == 0) {
    iVar2 = DAT_5057_0143;
    if (((DAT_5057_0145 != uVar9) || (DAT_5057_0143 != iVar5)) &&
       ((*(uint *)(iVar5 + 0xe) != DAT_5057_0145 || (*(int *)(iVar5 + 0xc) != DAT_5057_0143)))) {
      uVar10 = (uint)((ulong)DAT_5057_0135 >> 0x10);
      iVar7 = (int)DAT_5057_0135;
      if ((*(uint *)(iVar7 + 0x12) != uVar9) || (*(int *)(iVar7 + 0x10) != iVar5)) {
        if ((uVar10 == DAT_5057_0145) && (iVar7 == DAT_5057_0143)) {
          *(uint *)(iVar5 + 0x12) = DAT_5057_0145;
          *(int *)(iVar5 + 0x10) = iVar2;
          return 1;
        }
        uVar8 = *(undefined2 *)(iVar7 + 0x10);
        *(undefined2 *)(iVar5 + 0x12) = *(undefined2 *)(iVar7 + 0x12);
        *(undefined2 *)(iVar5 + 0x10) = uVar8;
      }
    }
  }
  if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
    iVar2 = FUN_3bd6_2237((int)DAT_5057_0135,DAT_5057_0135._2_2_);
    piVar1 = (int *)((int)DAT_5057_0135 + 0x24);
    *piVar1 = *piVar1 + iVar2 / 3 + 1;
  }
  return 1;
}

