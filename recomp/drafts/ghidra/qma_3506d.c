/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_00dd at 44f9:00dd
 * Census entries: 3D09:00DD
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

bool __cdecl16far FUN_44f9_00dd(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  uint in_DX;
  int iVar8;
  int iVar9;
  char *pcVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  
  FUN_4625_1249(4,0x4fe3);
  uVar11 = (undefined2)((ulong)param_2 >> 0x10);
  iVar9 = (int)param_2;
  uVar3 = FUN_141d_2648(*(undefined2 *)(iVar9 + 8),*(undefined2 *)(iVar9 + 10),0x4b);
  in_DX = in_DX | uVar3;
  iVar8 = (int)param_1;
  if (in_DX == 0) {
    uVar3 = FUN_141d_2648(*(undefined2 *)(iVar9 + 8),*(undefined2 *)(iVar9 + 10),0x4a);
    in_DX = in_DX | uVar3;
    if (in_DX == 0) {
      iVar7 = FUN_3bd6_2296(iVar8,param_1._2_2_,0x408,
                            *(undefined1 *)((int)*(undefined4 *)(iVar8 + 0x14) + 0xc));
      if (*(int *)(iVar8 + 0x1c) != 0 || *(int *)(iVar8 + 0x1e) != 0) {
        piVar1 = (int *)*(undefined4 *)(iVar8 + 0x1c);
        if (*piVar1 != 0 || ((int *)piVar1)[1] != 0) {
          uVar12 = (undefined2)((ulong)*(undefined4 *)*(undefined4 *)(iVar8 + 0x1c) >> 0x10);
          iVar4 = (int)*(undefined4 *)*(undefined4 *)(iVar8 + 0x1c);
          uVar2 = *(undefined4 *)((uint)*(byte *)(iVar4 + 0x13) * 4 + 0x4187);
          uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)(iVar4 + 0x12) * 0xb + 5);
          uVar13 = (undefined2)((ulong)uVar2 >> 0x10);
          in_DX = 0;
          iVar4 = (int)uVar2 + (uint)*(byte *)(iVar4 + 0xf) * 0x21;
          if ((*(uint *)(iVar4 + 0x1f) & 0x100) != 0) {
            iVar4 = FUN_141d_1753(*(undefined2 *)(iVar4 + 8),*(undefined2 *)(iVar4 + 4),
                                  *(undefined2 *)(iVar4 + 6));
            iVar7 = iVar7 + iVar4;
          }
        }
        uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar8 + 0x1c) >> 0x10);
        iVar4 = (int)*(undefined4 *)(iVar8 + 0x1c);
        if (*(int *)(iVar4 + 4) != 0 || *(int *)(iVar4 + 6) != 0) {
          uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar8 + 0x1c) >> 0x10);
          iVar4 = (int)*(undefined4 *)(iVar8 + 0x1c);
          in_DX = *(uint *)(iVar4 + 6);
          piVar1 = (int *)*(undefined4 *)(iVar8 + 0x1c);
          if ((in_DX != ((int *)piVar1)[1]) || (*(int *)(iVar4 + 4) != *piVar1)) {
            uVar2 = *(undefined4 *)((int)*(undefined4 *)(iVar8 + 0x1c) + 4);
            uVar12 = (undefined2)((ulong)uVar2 >> 0x10);
            iVar4 = (int)uVar2;
            uVar2 = *(undefined4 *)((uint)*(byte *)(iVar4 + 0x13) * 4 + 0x4187);
            uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)(iVar4 + 0x12) * 0xb + 5);
            uVar13 = (undefined2)((ulong)uVar2 >> 0x10);
            in_DX = 0;
            iVar4 = (int)uVar2 + (uint)*(byte *)(iVar4 + 0xf) * 0x21;
            if ((*(uint *)(iVar4 + 0x1f) & 0x100) != 0) {
              iVar4 = FUN_141d_1753(*(undefined2 *)(iVar4 + 8),*(undefined2 *)(iVar4 + 4),
                                    *(undefined2 *)(iVar4 + 6));
              iVar7 = iVar7 + iVar4;
            }
          }
        }
      }
      iVar4 = FUN_3bd6_2296(iVar8,param_1._2_2_,0x41e,
                            *(undefined1 *)((int)*(undefined4 *)(iVar8 + 0x14) + 7));
      iVar5 = FUN_3bd6_2296(iVar9,uVar11,0x41e,
                            *(undefined1 *)((int)*(undefined4 *)(iVar9 + 0x14) + 7));
      iVar6 = FUN_3bd6_2296(iVar9,uVar11,0x411,0);
      pcVar10 = (char *)(((iVar7 + iVar4) - iVar5) + iVar6);
      iVar7 = FUN_141d_0ea1(*(undefined1 *)(iVar9 + 0x2b),*(undefined1 *)(iVar9 + 0x2c),
                            *(undefined1 *)(iVar8 + 0x2b),*(undefined1 *)(iVar8 + 0x2c));
      if (iVar7 == 0) {
        pcVar10 = pcVar10 + 0x14;
      }
      iVar7 = FUN_141d_2648(*(undefined2 *)(iVar9 + 8),*(undefined2 *)(iVar9 + 10),0x8f);
      if (in_DX != 0 || iVar7 != 0) {
        pcVar10 = pcVar10 + -*(int *)(iVar7 + 0x12);
      }
      if ((*(byte *)(iVar9 + 0x30) & 0x10) != 0) {
        pcVar10 = (char *)s_you_must_have_two_potions__5f81_0601 + 0x15 + (int)pcVar10;
      }
      if ((int)pcVar10 < 6) {
        pcVar10 = (char *)0x6;
      }
      if (0x5f < (int)pcVar10) {
        pcVar10 = (char *)0x5f;
      }
      goto LAB_44f9_0382;
    }
  }
  pcVar10 = (char *)0x5b;
LAB_44f9_0382:
  iVar7 = FUN_174e_0573(100);
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == iVar8)) {
    iVar8 = DAT_5057_0145;
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x210,0x616d);
    if (iVar7 < (int)pcVar10) {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x215,0x616d);
    }
    else {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x21e,0x616d);
    }
    uVar13 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar7 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                          *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar9 + 0x2b),
                          *(undefined1 *)(iVar9 + 0x2c));
    if (iVar7 == 0) {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x22e,0x616d);
    }
    else {
      uVar11 = FUN_1f48_005f(iVar9,uVar11);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar11,iVar8);
    }
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x236,0x616d);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  *(int *)(iVar9 + 0x12) = param_1._2_2_;
  *(int *)(iVar9 + 0x10) = iVar8;
  return iVar7 < (int)pcVar10;
}

