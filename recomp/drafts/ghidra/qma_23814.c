/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1ce4 at 31b3:1ce4
 * Census entries: 29C3:1CE4
 */


undefined2 __cdecl16far FUN_31b3_1ce4(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar4 = (int)param_2;
  uVar1 = *(uint *)(iVar4 + 8);
  if ((int)param_1 != 0 || param_1._2_2_ != 0) {
    iVar2 = DAT_5057_0135._2_2_;
    iVar3 = (int)DAT_5057_0135;
    if (((DAT_5057_0135._2_2_ != param_1._2_2_) || ((int)DAT_5057_0135 != (int)param_1)) &&
       (((*(int *)(iVar4 + 8) == -0x7fc6 && (5 < *(byte *)((int)param_1 + 0x2f))) ||
        ((*(int *)(iVar4 + 8) == -0x7fc5 && (*(byte *)((int)param_1 + 0x2f) < 4)))))) {
      if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
        iVar3 = DAT_5057_0135._2_2_;
        uVar5 = FUN_1f48_005f((int)param_1,param_1._2_2_,0x4fe3);
        iVar4 = (uVar1 & 0x7fff) * 0x21;
        FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x435,
                      (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                      *(undefined2 *)(iVar4 + 0x1b),*(undefined2 *)(iVar4 + 0x1d),uVar5,iVar3);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      if (*(int *)((int)DAT_5057_0135 + 0x10) == 0 && *(int *)((int)DAT_5057_0135 + 0x12) == 0) {
        *(int *)((int)DAT_5057_0135 + 0x12) = param_1._2_2_;
        *(int *)(iVar3 + 0x10) = (int)param_1;
      }
    }
  }
  return 0;
}

