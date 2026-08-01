/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_086f at 227b:086f
 * Census entries: 1A8B:086F
 */


undefined2 __cdecl16far FUN_227b_086f(undefined2 param_1,undefined2 param_2)

{
  int iVar1;
  
  if (DAT_5a14_0ec4 == 0) {
    return 0;
  }
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,param_1,param_2,0x4fe3);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13dd,
                (char *)s_Opal_gem_50ae_4d61 + 3);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,DAT_5a14_0df2,
                DAT_5a14_0df4);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13e0,
                (char *)s_Opal_gem_50ae_4d61 + 3);
  iVar1 = (DAT_5a14_0ec4 + -1) * 4;
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                *(undefined2 *)(iVar1 + 0xdf2),*(undefined2 *)(iVar1 + 0xdf4));
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1416,
                (char *)s_Opal_gem_50ae_4d61 + 3);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

