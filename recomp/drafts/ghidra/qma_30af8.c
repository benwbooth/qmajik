/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_15e8 at 3f51:15e8
 * Census entries: 3761:15E8
 */


void FUN_3f51_15e8(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  uVar3 = (undefined2)((ulong)param_2 >> 0x10);
  iVar2 = (int)param_2;
  iVar1 = *(int *)(iVar2 + 8) + -1;
  if (iVar1 <= *(int *)((int)param_3 + 0x12)) {
    *(uint *)(iVar2 + 0x10) = *(uint *)(iVar2 + 0x10) | 2;
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd0,0x60d9);
    uVar3 = FUN_1d01_05e5(iVar2,uVar3);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar3,iVar1);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar4);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x155,0x60d9,0x4fe3);
}

