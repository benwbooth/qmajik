/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0c7c at 31b3:0c7c
 * Census entries: 29C3:0C7C
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_0c7c(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  
  FUN_3f51_41f9((int)param_1,param_1._2_2_,1,0x4fe3);
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x151,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  uVar3 = DAT_5057_0145;
  uVar1 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),*(undefined1 *)(DAT_5057_0143 + 0x2c),
                        *(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c));
  uVar3 = uVar3 | uVar1;
  if ((uVar3 != 0) && (iVar2 = FUN_174e_0573(0x14), iVar2 < 6)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x169,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  iVar2 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x5e);
  if ((uVar3 != 0 || iVar2 != 0) && (iVar2 = FUN_174e_0573(10), iVar2 < 6)) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x17f,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    uVar3 = DAT_5057_0145;
    iVar2 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)((int)param_1 + 0x2b)
                          ,*(undefined1 *)((int)param_1 + 0x2c));
    if (uVar3 != 0 || iVar2 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x198,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    FUN_141d_2a22((int)param_1,param_1._2_2_,(int)param_2,param_2._2_2_);
  }
  iVar2 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar2;
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    iVar2 = FUN_141d_19e1(DAT_5057_0143,DAT_5057_0145);
    if (iVar2 == 0) {
      FUN_141d_153a(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),
                    *(undefined2 *)((int)param_2 + 0x12),4,*(undefined1 *)((int)param_1 + 0x2e));
    }
    FUN_2de8_2d71(DAT_5057_0143,DAT_5057_0145);
  }
  return 1;
}

