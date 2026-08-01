/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_0bf1 at 3f51:0bf1
 * Census entries: 3761:0BF1
 */


undefined2 __cdecl16far FUN_3f51_0bf1(undefined4 param_1,int *param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  int iVar4;
  undefined2 uVar5;
  int iVar6;
  
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  piVar3 = (int *)param_2;
  if (piVar3[6] != 0x80) {
    iVar6 = (int)((ulong)param_1 >> 0x10);
    iVar4 = (int)param_1;
    if ((*(byte *)(iVar4 + 0x2d) & 0x80) == 0) {
      piVar3[9] = piVar3[9] - param_3;
      if (((piVar3[9] != 0) && (DAT_5057_0145 == iVar6)) && (DAT_5057_0143 == iVar4)) {
        iVar1 = piVar3[1];
        iVar2 = *param_2;
        if ((iVar1 != 0 || iVar2 != 0) && (*(int *)(iVar2 + 8) == 0x49)) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13f,0x60d9,
                        0x4fe3);
          iVar4 = *(int *)(iVar2 + 0x12) * 0x21;
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        *(undefined2 *)(iVar4 + 0x1b),*(undefined2 *)(iVar4 + 0x1d));
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
      }
      if (piVar3[9] == 0) {
        FUN_141d_2a22(iVar4,iVar6,piVar3,uVar5);
      }
    }
  }
  return 1;
}

