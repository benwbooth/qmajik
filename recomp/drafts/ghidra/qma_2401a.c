/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_24ea at 31b3:24ea
 * Census entries: 29C3:24EA
 */


int __cdecl16far FUN_31b3_24ea(int param_1,int param_2,undefined4 param_3,int param_4)

{
  if (*(byte *)((int)DAT_5057_0135 + 0x2f) < 4) {
    if ((DAT_5057_0145 == param_2) && (DAT_5057_0143 == param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x4d7,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
    }
    param_4 = *(int *)((int)param_3 + 0x12) + param_4;
  }
  return param_4;
}

