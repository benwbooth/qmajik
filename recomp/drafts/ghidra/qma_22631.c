/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0b01 at 31b3:0b01
 * Census entries: 29C3:0B01
 */


void FUN_31b3_0b01(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  long lVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  int iVar5;
  undefined2 uVar6;
  
  uVar6 = (undefined2)((ulong)param_3 >> 0x10);
  iVar5 = (int)param_3;
  lVar1 = (ulong)(*(int *)(iVar5 + 0x12) / 5 + 1) * 0xffff;
  uVar3 = (undefined2)((ulong)lVar1 >> 0x10);
  iVar2 = FUN_141d_2521((int)param_2,param_2._2_2_,0x80,0,(int)lVar1,0x408,0,0x4fe3);
  *(undefined2 *)(iVar2 + 0xc) = 1;
  FUN_141d_26de(0,(int)param_2,param_2._2_2_,0,0,iVar2,uVar3,*(int *)(iVar5 + 0x12) * 0x14 + 0x1e,
                0x8e,0);
  lVar1 = (ulong)*(uint *)(iVar5 + 0x12) * 0xffff;
  uVar4 = (undefined2)((ulong)lVar1 >> 0x10);
  iVar5 = FUN_31b3_00f9(0x80,0,(int)lVar1,0x40b,0);
  *(undefined2 *)(iVar5 + 0xc) = 1;
  uVar6 = uVar4;
  FUN_31b3_01cb(iVar2,uVar3,iVar5,uVar4);
  uVar3 = FUN_31b3_00f9(0x49,0,7,0,0);
  FUN_31b3_01cb(iVar5,uVar4,uVar3,uVar6);
  FUN_31b3_0229(0x70,*(undefined1 *)((int)param_2 + 0x2b),*(undefined1 *)((int)param_2 + 0x2c));
  if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x137,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  iVar2 = DAT_5057_0145;
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa3,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  uVar6 = FUN_1f48_005f((int)param_2,param_2._2_2_);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,iVar2);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x146,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

