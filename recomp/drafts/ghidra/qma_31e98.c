/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_2988 at 3f51:2988
 * Census entries: 3761:2988
 */


void FUN_3f51_2988(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  char cVar1;
  undefined2 uVar2;
  undefined2 in_DX;
  int iVar3;
  int iVar4;
  
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3d1,0x60d9,0x4fe3);
  uVar2 = FUN_1d01_05e5((int)param_2,param_2._2_2_);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar2,in_DX);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13a,0x60d9);
  uVar2 = (undefined2)((ulong)param_3 >> 0x10);
  iVar3 = 0x32 - *(int *)((int)param_3 + 0x12);
  cVar1 = FUN_174e_0573(iVar3);
  iVar4 = CONCAT11((char)((uint)iVar3 >> 8),'2' - cVar1);
  *(char *)((int)param_2 + 10) = *(char *)((int)param_2 + 10) + ('2' - cVar1);
  iVar3 = FUN_141d_2648(*(undefined2 *)((int)param_2 + 0x14),*(undefined2 *)((int)param_2 + 0x16),
                        0x8e);
  if (iVar4 == 0 && iVar3 == 0) {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,999,0x60d9);
  }
  else {
    *(int *)(iVar3 + 0x12) = *(int *)(iVar3 + 0x12) - *(int *)((int)param_3 + 0x12);
    if (*(int *)(iVar3 + 0x12) < 2) {
      FUN_141d_2ce5((int)param_2,param_2._2_2_,iVar3,iVar4);
    }
    else {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3d5,0x60d9);
    }
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x3e0,0x60d9);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

