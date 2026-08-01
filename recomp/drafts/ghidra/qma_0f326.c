/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_2316 at 1d01:2316
 * Census entries: 1511:2316
 */


int __cdecl16far FUN_1d01_2316(undefined4 param_1,undefined4 param_2,int param_3)

{
  uint uVar1;
  uint uVar2;
  uint in_DX;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  
  uVar8 = 0x4fe3;
  iVar5 = 0;
  iVar4 = 0;
  do {
    iVar3 = (int)param_1;
    uVar7 = (undefined2)((ulong)param_1 >> 0x10);
    if (2 < iVar4) {
LAB_1d01_2392:
      if (iVar5 != 0) {
        uVar8 = FUN_1f48_005f(iVar3,uVar7);
        FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                      (char *)s_pair_of_boots_of_jumping_50ae_458d + 0xe,
                      (char *)s_long_knife_50ae_43f6 + 8,uVar8,in_DX);
        if (iVar4 == 0) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        (char *)s_throwing_knife_50ae_450c + 5,(char *)s_long_knife_50ae_43f6 + 8);
        }
        else if (iVar4 == 1) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        (char *)s_throwing_knife_50ae_450c + 0xd,(char *)s_long_knife_50ae_43f6 + 8)
          ;
        }
        else if (iVar4 == 2) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        (char *)s_pair_of_boots_of_kicking_50ae_45a6 + 0x14,
                        (char *)s_long_knife_50ae_43f6 + 8);
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      return param_3;
    }
    uVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),
                          *(undefined2 *)(iVar4 * 4 + 0x42de),uVar8);
    uVar1 = in_DX | uVar1;
    in_DX = 0;
    if (uVar1 != 0) {
      uVar6 = (undefined2)((ulong)param_2 >> 0x10);
      uVar2 = FUN_141d_2648(*(undefined2 *)((int)param_2 + 0x14),
                            *(undefined2 *)((int)param_2 + 0x16),4);
      in_DX = uVar1 | uVar2;
      if ((in_DX != 0) && (*(int *)(uVar2 + 0x12) == *(int *)(iVar4 * 4 + 0x42e0))) {
        iVar5 = param_3 << 1;
        goto LAB_1d01_2392;
      }
    }
    iVar4 = iVar4 + 1;
  } while( true );
}

