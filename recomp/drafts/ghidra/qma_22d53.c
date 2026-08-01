/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1223 at 31b3:1223
 * Census entries: 29C3:1223
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_1223(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar4 = (int)param_2;
  FUN_3844_0cde((int)param_1,param_1._2_2_,*(undefined2 *)(iVar4 + 0x12),0x4fe3);
  iVar1 = FUN_174e_0573(10);
  if (iVar1 < 4) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(699,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    uVar3 = DAT_5057_0145;
    uVar2 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)((int)param_1 + 0x2b)
                          ,*(undefined1 *)((int)param_1 + 0x2c));
    uVar3 = uVar3 | uVar2;
    if (uVar3 != 0) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      uVar5 = FUN_1f48_005f((int)param_1,param_1._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar5,uVar3);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2e0,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    FUN_141d_2a22((int)param_1,param_1._2_2_,iVar4,uVar5);
  }
  else if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    iVar1 = FUN_141d_19e1(DAT_5057_0143,DAT_5057_0145);
    if (iVar1 == 0) {
      FUN_141d_153a(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),
                    *(undefined2 *)(iVar4 + 0x12),4,*(undefined1 *)((int)param_1 + 0x2e));
    }
    FUN_2de8_2d71((int)param_1,param_1._2_2_);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x305,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 1;
}

