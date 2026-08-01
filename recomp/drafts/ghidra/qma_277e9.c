/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_2329 at 354c:2329
 * Census entries: 2D5C:2329
 */


undefined2 __cdecl16far FUN_354c_2329(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int in_DX;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  if (*(int *)((int)param_2 + 8) == 0x3e) {
    iVar4 = 0x7d;
  }
  else {
    iVar4 = 0xa4;
  }
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  iVar2 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),iVar4,0x4fe3);
  if (in_DX != 0 || iVar2 != 0) {
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4f5,0x5f81);
      if (iVar4 == 0x7d) {
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x519,0x5f81);
      }
      else {
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x522,0x5f81);
      }
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    piVar1 = (int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10);
    *piVar1 = *piVar1 - (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10) / 6 + 1);
    if (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10) < 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x52d,0x5f81);
    }
  }
  return 0;
}

