/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_3ec7 at 3f51:3ec7
 * Census entries: 3761:3EC7
 */


void FUN_3f51_3ec7(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  
  uVar6 = (undefined2)((ulong)param_3 >> 0x10);
  uVar5 = *(uint *)((int)param_3 + 8) & 0x7fff;
  iVar3 = (int)((ulong)uVar5 * 0x21 >> 0x10);
  uVar7 = (undefined2)((ulong)param_2 >> 0x10);
  iVar4 = (int)param_2;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar4 + 0x14),*(undefined2 *)(iVar4 + 0x16),
                        *(undefined2 *)((int)((ulong)uVar5 * 0x21) + 0x15),0x4fe3);
  if (iVar1 == 0 && iVar3 == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x5cd,0x60d9);
  }
  iVar2 = *(int *)((int)param_3 + 0x12);
  if ((*(uint *)(uVar5 * 0x21 + 9) & 0x40) != 0) {
    iVar2 = iVar2 / 10 + 1;
  }
  if ((*(uint *)(uVar5 * 0x21 + 9) & 0x20) != 0) {
    iVar2 = iVar2 << 2;
  }
  if ((*(uint *)(uVar5 * 0x21 + 9) & 0x80) != 0) {
    iVar2 = -iVar2;
  }
  if (*(int *)(uVar5 * 0x21 + 0x15) == 0x9a) {
    iVar2 = iVar2 / 2;
    if (iVar2 == 0) {
      iVar2 = 1;
    }
    if (10 < *(int *)(iVar1 + 0x12) + iVar2) {
      iVar2 = 0;
    }
  }
  if ((*(int *)(uVar5 * 0x21 + 0x15) == 0x99) &&
     (iVar2 = iVar2 * 5, 0x32 < *(int *)(iVar1 + 0x12) + iVar2)) {
    iVar2 = 0;
  }
  uVar6 = (undefined2)((ulong)uVar5 * 0x21 >> 0x10);
  if ((*(int *)((int)((ulong)uVar5 * 0x21) + 0x15) == 0x9b) && (10 < *(int *)(iVar1 + 0x12) + iVar2)
     ) {
    iVar2 = 0;
  }
  FUN_4625_1249(7);
  if (iVar2 != 0) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3d1,0x60d9);
    uVar7 = FUN_1d01_05e5(iVar4,uVar7);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar7,uVar6);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13a,0x60d9);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(uVar5 * 0x21 + 0x1b),*(undefined2 *)(uVar5 * 0x21 + 0x1d));
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x5de,0x60d9);
}

