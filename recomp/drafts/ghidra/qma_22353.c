/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0823 at 31b3:0823
 * Census entries: 29C3:0823
 */


undefined2 __cdecl16far FUN_31b3_0823(undefined4 param_1)

{
  char *pcVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  iVar2 = FUN_174e_0573(0x14,0x4fe3);
  if (iVar2 < 0xb) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0xb4,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    iVar2 = DAT_5057_0145;
    iVar3 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0x2b),
                          *(undefined1 *)((int)param_1 + 0x2c));
    if (iVar3 != 0) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      uVar4 = FUN_1f48_005f((int)param_1,param_1._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar4,iVar2);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,199,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    iVar2 = FUN_174e_0573(0x14,uVar4);
    if (iVar2 < 0xb) {
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0xd6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      pcVar1 = (char *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x19);
      *pcVar1 = *pcVar1 + '\x01';
    }
    iVar2 = FUN_174e_0573(0x14,uVar4);
    if (iVar2 < 0xb) {
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0xe5,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      pcVar1 = (char *)((int)*(undefined4 *)((int)param_1 + 0x14) + 6);
      *pcVar1 = *pcVar1 + -1;
    }
    iVar2 = FUN_174e_0573(0x14,uVar4);
    if (iVar2 < 0xb) {
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0xf4,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      pcVar1 = (char *)((int)*(undefined4 *)((int)param_1 + 0x14) + 7);
      *pcVar1 = *pcVar1 + -1;
    }
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      FUN_4874_000a((int)param_1,param_1._2_2_);
    }
  }
  return 0;
}

