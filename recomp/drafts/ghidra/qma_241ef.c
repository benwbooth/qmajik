/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_26bf at 31b3:26bf
 * Census entries: 29C3:26BF
 */


undefined2 __cdecl16far FUN_31b3_26bf(undefined4 param_1)

{
  int iVar1;
  undefined2 uVar2;
  int in_DX;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  int iVar6;
  
  uVar5 = 0x4fe3;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 0x14),*(undefined2 *)(iVar3 + 0x16),0x801d,0x4fe3);
  if (iVar1 != 0 || in_DX != 0) {
    FUN_141d_2ce5(iVar3,uVar4,iVar1,in_DX);
    in_DX = DAT_5057_0135._2_2_;
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x50a,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 0x14),*(undefined2 *)(iVar3 + 0x16),0x3c,uVar5);
  if (iVar1 != 0 || in_DX != 0) {
    FUN_141d_2ce5(iVar3,uVar4,iVar1,in_DX);
    in_DX = DAT_5057_0135._2_2_;
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x51e,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 0x14),*(undefined2 *)(iVar3 + 0x16),0x3d,uVar5);
  if (iVar1 != 0 || in_DX != 0) {
    *(undefined2 *)(iVar1 + 8) = 0x8032;
    iVar6 = in_DX;
    FUN_31b3_2e29(iVar3,uVar4,iVar1,in_DX);
    FUN_141d_2ce5(iVar3,uVar4,iVar1,iVar6);
    uVar2 = FUN_141d_2648(*(undefined2 *)(iVar3 + 0x14),*(undefined2 *)(iVar3 + 0x16),0x3e);
    FUN_141d_2ce5(iVar3,uVar4,uVar2,in_DX,uVar5,uVar2,in_DX);
  }
  if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x531,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 1;
}

