/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_0850 at 3bd6:0850
 * Census entries: 33E6:0850
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_0850(undefined4 param_1)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  uint in_DX;
  uint uVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  
  uVar9 = 0x4fe3;
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  uVar1 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x89,0x4fe3);
  in_DX = in_DX | uVar1;
  if (in_DX == 0) {
    iVar6 = (int)*(undefined4 *)(iVar5 + 0x10);
    iVar2 = (int)((ulong)*(undefined4 *)(iVar5 + 0x10) >> 0x10);
    if (iVar6 == 0 && iVar2 == 0) {
      uVar7 = 0;
    }
    else {
      uVar8 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      uVar1 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                            *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                            *(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c));
      in_DX = in_DX | uVar1;
      if (in_DX != 0) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8d,0x60a4);
        uVar9 = FUN_1f48_005f(iVar5,uVar7);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar9,in_DX);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa9,0x60a4);
        iVar3 = *(int *)(iVar5 + 0x12);
        if ((iVar3 == DAT_5057_0145) && (*(int *)(iVar5 + 0x10) == DAT_5057_0143)) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xbb,0x60a4);
        }
        else {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xc1,0x60a4);
          uVar7 = FUN_1f48_005f(iVar6,iVar2);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar7,iVar3);
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      uVar1 = FUN_141d_2648(*(undefined2 *)(iVar6 + 8),*(undefined2 *)(iVar6 + 10),0x1a,uVar9);
      uVar4 = in_DX | uVar1;
      if (uVar4 != 0) {
        FUN_141d_2a22(iVar6,iVar2,uVar1,in_DX);
      }
      iVar3 = FUN_44f9_00dd(iVar5,uVar7,iVar6,iVar2);
      if (iVar3 != 0) {
        FUN_4625_1249(1);
        uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        uVar1 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                              *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                              *(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c));
        uVar4 = uVar4 | uVar1;
        if (uVar4 != 0) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8d,0x60a4);
          uVar9 = FUN_1f48_005f(iVar5,uVar7);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar9,uVar4);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,199,0x60a4);
          iVar3 = *(int *)(iVar5 + 0x12);
          if ((iVar3 == DAT_5057_0145) && (*(int *)(iVar5 + 0x10) == DAT_5057_0143)) {
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xbb,0x60a4);
          }
          else {
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xc1,0x60a4);
            uVar7 = FUN_1f48_005f(iVar6,iVar2);
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar7,iVar3);
          }
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        FUN_437f_0ea3(iVar5,uVar7,iVar6,iVar2);
      }
      iVar2 = FUN_44f9_04ea(iVar5,uVar7);
      iVar6 = FUN_3bd6_2237(iVar5,uVar7);
      *(int *)(iVar5 + 0x24) = *(int *)(iVar5 + 0x24) + iVar6 / iVar2 + 1;
      uVar7 = 1;
    }
  }
  else {
    do {
      iVar2 = FUN_174e_0573(9);
    } while (iVar2 == 5);
    uVar7 = FUN_227b_0c00(iVar5,uVar7,iVar2);
  }
  return uVar7;
}

