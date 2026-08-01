/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0ff2 at 31b3:0ff2
 * Census entries: 29C3:0FF2
 */


undefined2 __cdecl16far FUN_31b3_0ff2(int param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  
  if ((DAT_5057_0145 == param_2) && (DAT_5057_0143 == param_1)) {
    iVar1 = FUN_174e_0573(10,0x4fe3);
    if (iVar1 < 6) {
      iVar1 = (*(uint *)((int)param_3 + 8) & 0x7fff) * 0x21;
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x21e,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(iVar1 + 0x1b),*(undefined2 *)(iVar1 + 0x1d));
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  FUN_3844_0008(param_1,param_2);
  return 1;
}

