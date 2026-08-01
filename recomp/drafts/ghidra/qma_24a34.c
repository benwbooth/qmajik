/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2f04 at 31b3:2f04
 * Census entries: 29C3:2F04
 */


void FUN_31b3_2f04(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int extraout_DX;
  int iVar2;
  
  FUN_31b3_2976(0x31b3,(int)param_2,param_2._2_2_,(int)param_3,param_3._2_2_,0x4fe3);
  iVar2 = extraout_DX;
  FUN_31b3_283b((int)param_2,param_2._2_2_,(int)param_3,param_3._2_2_);
  *(undefined2 *)((int)param_3 + 8) = 0x8032;
  FUN_31b3_2e29((int)param_2,param_2._2_2_,(int)param_3,param_3._2_2_);
  iVar1 = FUN_141d_2648(*(undefined2 *)((int)param_2 + 0x14),*(undefined2 *)((int)param_2 + 0x16),
                        0x3e);
  if (iVar1 != 0 || iVar2 != 0) {
    FUN_141d_2ce5((int)param_2,param_2._2_2_,iVar1,iVar2);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x63e,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

