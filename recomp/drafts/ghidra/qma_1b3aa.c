/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_419a at 2721:419a
 * Census entries: 1F31:419A
 */


int __cdecl16far FUN_2721_419a(undefined4 param_1,int param_2)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  
  iVar7 = (int)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  if (*(int *)(iVar5 + 0x1c) != 0 || *(int *)(iVar5 + 0x1e) != 0) {
    uVar8 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
    iVar6 = (int)*(undefined4 *)(iVar5 + 0x1c);
    uVar1 = *(uint *)(iVar6 + 10);
    uVar2 = *(uint *)(iVar6 + 8);
    uVar4 = uVar1 | uVar2;
    if ((uVar4 != 0) &&
       (iVar6 = FUN_141d_2648(*(undefined2 *)(uVar2 + 0x14),*(undefined2 *)(uVar2 + 0x16),0x8e,
                              0x4fe3), uVar4 == 0 && iVar6 == 0)) {
      iVar6 = FUN_3bd6_2296(iVar5,iVar7,0x41e,
                            *(undefined1 *)((int)*(undefined4 *)(iVar5 + 0x14) + 7));
      iVar3 = FUN_174e_0573(100);
      if (iVar3 < iVar6 * 2) {
        if ((DAT_5057_0145 == iVar7) && (DAT_5057_0143 == iVar5)) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa1f,
                        (char *)s_sparkling_fountain_50ae_4ee9 + 8);
        }
        else {
          iVar3 = DAT_5057_0145;
          uVar8 = FUN_1f48_005f(iVar5,iVar7);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa2c,
                        (char *)s_sparkling_fountain_50ae_4ee9 + 8,uVar8,iVar3);
        }
        iVar5 = FUN_174e_0573(100);
        if (iVar5 < iVar6 * 2) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3d,
                        (char *)s_sparkling_fountain_50ae_4ee9 + 8);
          *(char *)(uVar2 + 10) = *(char *)(uVar2 + 10) - (char)(param_2 / 4);
        }
        else {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa45,
                        (char *)s_sparkling_fountain_50ae_4ee9 + 8);
          iVar5 = FUN_174e_0573(param_2);
          *(char *)(uVar2 + 10) = *(char *)(uVar2 + 10) - (char)((param_2 - iVar5) / 4);
        }
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa4f,
                      (char *)s_sparkling_fountain_50ae_4ee9 + 8);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
    }
  }
  return param_2;
}

