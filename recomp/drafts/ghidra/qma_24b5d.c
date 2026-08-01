/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_302d at 31b3:302d
 * Census entries: 29C3:302D
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_302d(undefined4 param_1,int param_2)

{
  byte bVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = FUN_3bd6_14fc((int)param_1,param_1._2_2_,0x2a,0x4fe3);
  bVar1 = *(byte *)((int)param_1 + 0x28);
  iVar3 = FUN_174e_0573(100);
  if ((int)(iVar2 + (uint)bVar1) <= iVar3 + param_2) {
    return 0;
  }
  if (((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) &&
     (iVar2 = DAT_5057_0145,
     iVar3 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                           *(undefined1 *)(DAT_5057_0143 + 0x2c),
                           *(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c)
                          ), iVar2 == 0 && iVar3 == 0)) {
    return 1;
  }
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x690,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  else {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x698,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x69e,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

