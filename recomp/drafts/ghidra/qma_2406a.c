/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_253a at 31b3:253a
 * Census entries: 29C3:253A
 */


void FUN_31b3_253a(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  int iVar4;
  uint uVar5;
  undefined2 uVar6;
  
  uVar6 = (undefined2)((ulong)param_3 >> 0x10);
  iVar4 = (int)param_3;
  uVar5 = *(uint *)(iVar4 + 8) & 0x7fff;
  uVar2 = (undefined2)((ulong)uVar5 * 0x21 >> 0x10);
  iVar1 = FUN_141d_2521((int)param_2,param_2._2_2_,
                        *(undefined2 *)((int)((ulong)uVar5 * 0x21) + 0x15),0,
                        *(int *)(iVar4 + 0x12) * -2,0x411,*(undefined2 *)(uVar5 * 0x21 + 0x1f),
                        0x4fe3);
  *(undefined2 *)(iVar1 + 0xc) = 1;
  FUN_141d_26de(0,(int)param_2,param_2._2_2_,0,0,iVar1,uVar2,*(int *)(iVar4 + 0x12) * 6,0x8e,0);
  uVar3 = (undefined2)((ulong)uVar5 * 0x21 >> 0x10);
  uVar6 = FUN_31b3_00f9(*(undefined2 *)((int)((ulong)uVar5 * 0x21) + 0x15),0,
                        *(int *)(iVar4 + 0x12) << 1,0x412,*(undefined2 *)(uVar5 * 0x21 + 0x1f));
  FUN_31b3_01cb(iVar1,uVar2,uVar6,uVar3);
  FUN_31b3_0229(0x2b,*(undefined1 *)((int)param_2 + 0x2b),*(undefined1 *)((int)param_2 + 0x2c));
  if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x4ea,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  iVar1 = DAT_5057_0145;
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  uVar6 = FUN_1f48_005f((int)param_2,param_2._2_2_);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,iVar1);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fc,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

