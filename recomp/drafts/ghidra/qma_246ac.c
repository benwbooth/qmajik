/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2b7c at 31b3:2b7c
 * Census entries: 29C3:2B7C
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_2b7c(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int in_DX;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  iVar2 = *(int *)((int)param_2 + 0x12);
  while( true ) {
    iVar4 = (int)((ulong)param_1 >> 0x10);
    iVar3 = (int)param_1;
    iVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),0x4c,uVar5);
    if ((iVar1 == 0 && in_DX == 0) || (iVar2 < 1)) {
      return 1;
    }
    if (iVar2 < *(int *)(iVar1 + 0x12)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x5e4,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    iVar2 = iVar2 - *(int *)(iVar1 + 0x12);
    FUN_141d_2a22(iVar3,iVar4,iVar1,in_DX);
    if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar3)) break;
    iVar1 = DAT_5057_0145;
    iVar3 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar3 + 0x2b),
                          *(undefined1 *)(iVar3 + 0x2c));
    in_DX = 0;
    if (iVar1 != 0 || iVar3 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x5d8,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x5c9,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

