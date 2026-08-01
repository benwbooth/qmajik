/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0411 at 31b3:0411
 * Census entries: 29C3:0411
 */


void FUN_31b3_0411(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int *piVar1;
  undefined2 uVar2;
  int iVar3;
  int iVar4;
  
  iVar4 = (int)((ulong)param_2 >> 0x10);
  iVar3 = (int)param_2;
  if ((((*(char *)(iVar3 + 0x27) == '\x03') || (*(char *)(iVar3 + 0x27) == '\x05')) ||
      (*(char *)(iVar3 + 0x27) == '\x06')) || (*(char *)(iVar3 + 0x27) == '\t')) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x56,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
  }
  piVar1 = (int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10);
  *piVar1 = *piVar1 + (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0xe) *
                      *(int *)((int)param_3 + 0x12)) / 0x1e;
  if (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0xe) <
      *(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10)) {
    uVar2 = *(undefined2 *)((int)*(undefined4 *)(iVar3 + 0x14) + 0xe);
  }
  else {
    uVar2 = *(undefined2 *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10);
  }
  *(undefined2 *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10) = uVar2;
  if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar3)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x73,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x83,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
}

