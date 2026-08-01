/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_20b3 at 31b3:20b3
 * Census entries: 29C3:20B3
 */


undefined2 __cdecl16far FUN_31b3_20b3(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 in_DX;
  int iVar2;
  undefined2 uVar3;
  
  if (((int)param_1 != 0 || param_1._2_2_ != 0) && (*(int *)((int)param_1 + 0x10) != 0x80)) {
    uVar3 = (undefined2)((ulong)param_2 >> 0x10);
    iVar2 = (int)param_2;
    if ((*(int *)(iVar2 + 0xc) != 0x80) &&
       ((*(char *)((int)param_1 + 0xd) != '\0' && (*(char *)((int)param_1 + 0xe) != '\0')))) {
      iVar1 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0xd),
                            *(undefined1 *)((int)param_1 + 0xe),0x4fe3);
      if (iVar1 != 0) {
        if (*(int *)(iVar2 + 8) == -0x7ff0) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x477,
                        (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        if (*(int *)(iVar2 + 8) == -0x7fef) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x48a,
                        (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        uVar3 = FUN_1d01_05e5((int)param_1,param_1._2_2_);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar3,in_DX);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4a0,
                      (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      FUN_141d_2dea((int)param_1,param_1._2_2_,iVar2,uVar3);
    }
  }
  return 1;
}

