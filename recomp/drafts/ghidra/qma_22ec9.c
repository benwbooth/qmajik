/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1399 at 31b3:1399
 * Census entries: 23CC:7309
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_1399(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  uint uVar2;
  undefined2 uVar3;
  uint uVar4;
  
  iVar1 = FUN_3844_0e55((undefined2)DAT_5057_0135,DAT_5057_0135._2_2_,(int)param_1,param_1._2_2_,
                        0x4fe3);
  if (iVar1 == 0) {
    do {
      iVar1 = FUN_174e_0573(9);
    } while (iVar1 == 5);
  }
  FUN_3f51_41f9((int)param_1,param_1._2_2_,1);
  FUN_141d_2521((int)param_1,param_1._2_2_,0xa9,*(undefined2 *)((int)param_2 + 0x12),iVar1,0x414,
                0x8c);
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(800,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  uVar4 = DAT_5057_0145;
  uVar2 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),*(undefined1 *)(DAT_5057_0143 + 0x2c),
                        *(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c));
  uVar4 = uVar4 | uVar2;
  if (uVar4 != 0) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    uVar3 = FUN_1f48_005f((int)param_1,param_1._2_2_);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar3,uVar4);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x335,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 1;
}

