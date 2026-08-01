/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2f91 at 31b3:2f91
 * Census entries: 29C3:2F91
 */


void FUN_31b3_2f91(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int in_DX;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  
  uVar7 = 0x4fe3;
  uVar5 = (undefined2)((ulong)param_3 >> 0x10);
  iVar2 = *(int *)((int)param_3 + 0x12);
  do {
    uVar6 = (undefined2)((ulong)param_2 >> 0x10);
    iVar4 = (int)param_2;
    iVar1 = FUN_141d_2648(*(undefined2 *)(iVar4 + 8),*(undefined2 *)(iVar4 + 10),0x38,uVar7);
    while( true ) {
      if ((iVar1 == 0 && in_DX == 0) || (iVar2 < 1)) {
        if (iVar1 == 0 && in_DX == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x669,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x67c,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      iVar2 = iVar2 - *(int *)(iVar1 + 0x12);
      if (-1 < iVar2) break;
      *(int *)(iVar1 + 0x12) = *(int *)(iVar1 + 0x12) - *(int *)((int)param_3 + 0x12);
    }
    iVar3 = iVar2;
    FUN_141d_2a22(iVar4,uVar6,iVar1,in_DX);
    in_DX = iVar3;
  } while( true );
}

