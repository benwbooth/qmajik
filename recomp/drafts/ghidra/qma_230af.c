/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_157f at 31b3:157f
 * Census entries: 29C3:157F
 */


undefined2 __cdecl16far FUN_31b3_157f(int param_1,int param_2)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  iVar1 = FUN_174e_0573(0x14,0x4fe3);
  if (iVar1 < 2) {
    if ((DAT_5057_0145 == param_2) && (DAT_5057_0143 == param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x364,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    do {
      iVar1 = FUN_174e_0573(9,uVar2);
    } while (iVar1 == 5);
    FUN_227b_0c00(param_1,param_2,iVar1);
    FUN_3844_0008(param_1,param_2);
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  return uVar2;
}

