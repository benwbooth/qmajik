/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_16b8 at 31b3:16b8
 * Census entries: 29C3:16B8
 */


void FUN_31b3_16b8(undefined2 param_1,undefined4 param_2)

{
  int iVar1;
  int in_DX;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  uVar3 = (undefined2)((ulong)param_2 >> 0x10);
  iVar2 = (int)param_2;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar2 + 8),*(undefined2 *)(iVar2 + 10),0x8b,0x4fe3);
  if (in_DX != 0 || iVar1 != 0) {
    FUN_141d_2a22(iVar2,uVar3,iVar1,in_DX);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(900,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar4,iVar1);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x3a3,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar4,iVar1);
}

