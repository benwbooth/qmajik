/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_06b3 at 31b3:06b3
 * Census entries: 29C3:06B3
 */


void FUN_31b3_06b3(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  long lVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  undefined2 uVar5;
  int iVar6;
  undefined2 uVar7;
  
  uVar7 = (undefined2)((ulong)param_3 >> 0x10);
  iVar6 = (int)param_3;
  iVar4 = *(int *)(iVar6 + 0x12) % 4;
  iVar2 = FUN_141d_2521((int)param_2,param_2._2_2_,0x7f,0,*(int *)(iVar6 + 0x12) / 4 + 1,0x408,0,
                        0x4fe3);
  *(undefined2 *)(iVar2 + 0xc) = 1;
  lVar1 = (ulong)*(uint *)(iVar6 + 0x12) * 0x1e;
  uVar5 = (undefined2)((ulong)lVar1 >> 0x10);
  FUN_141d_26de(0,(int)param_2,param_2._2_2_,0,0,iVar2,iVar4,(int)lVar1 + 0x1e,0x8e,0);
  iVar6 = FUN_31b3_00f9(0x7f,0,*(undefined2 *)(iVar6 + 0x12),0x40b,0);
  *(undefined2 *)(iVar6 + 0xc) = 1;
  uVar7 = uVar5;
  FUN_31b3_01cb(iVar2,iVar4,iVar6,uVar5);
  uVar3 = FUN_31b3_00f9(0x49,0,6,0,0);
  FUN_31b3_01cb(iVar6,uVar5,uVar3,uVar7);
  FUN_31b3_0229(0x2b,*(undefined1 *)((int)param_2 + 0x2b),*(undefined1 *)((int)param_2 + 0x2c));
  if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x93,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  iVar2 = DAT_5057_0145;
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  uVar7 = FUN_1f48_005f((int)param_2,param_2._2_2_);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar7,iVar2);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa8,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

