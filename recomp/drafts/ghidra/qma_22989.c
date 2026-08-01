/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0e59 at 31b3:0e59
 * Census entries: 29C3:0E59
 */


void FUN_31b3_0e59(undefined2 param_1,undefined4 param_2,undefined2 param_3,undefined2 param_4)

{
  int iVar1;
  undefined2 uVar2;
  int iVar3;
  int iVar4;
  
  iVar4 = (int)((ulong)param_2 >> 0x10);
  iVar3 = (int)param_2;
  iVar1 = FUN_3bd6_2296(iVar3,iVar4,0x41b,*(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x14) + 9),
                        0x4fe3);
  if (iVar1 < 0xe) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(param_3,param_4);
  }
  if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar3)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(param_3,param_4);
  }
  iVar1 = DAT_5057_0145;
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  uVar2 = FUN_1f48_005f(iVar3,iVar4);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar2,iVar1);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1bf,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

