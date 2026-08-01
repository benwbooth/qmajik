/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1073 at 31b3:1073
 * Census entries: 29C3:1073
 */


undefined2 __cdecl16far FUN_31b3_1073(undefined4 param_1,undefined4 param_2)

{
  undefined2 uVar1;
  int iVar2;
  undefined2 in_DX;
  int iVar3;
  uint uVar4;
  undefined2 uVar5;
  undefined4 uVar6;
  
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar3 = (int)param_2;
  iVar2 = *(int *)(iVar3 + 8);
  if (iVar2 == -0x7ff8) {
    uVar6 = FUN_31b3_0e59(0x31b3,(int)param_1,param_1._2_2_,0x22f,
                          (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
  }
  else {
    if (iVar2 != -0x7ff7) {
      if (iVar2 == -0x7ff6) {
        uVar6 = FUN_31b3_0e59(0x31b3,(int)param_1,param_1._2_2_,0x249,
                              (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
        in_DX = (undefined2)((ulong)uVar6 >> 0x10);
        if ((int)uVar6 == 1) {
          return 1;
        }
      }
      goto LAB_31b3_10e6;
    }
    uVar6 = FUN_31b3_0e59(0x31b3,(int)param_1,param_1._2_2_,0x267,
                          (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
  }
  in_DX = (undefined2)((ulong)uVar6 >> 0x10);
  if ((int)uVar6 == 1) {
    return 1;
  }
LAB_31b3_10e6:
  if ((*(byte *)((int)param_1 + 0x2d) & 4) == 0) {
    uVar4 = *(uint *)(iVar3 + 8) & 0x7fff;
    uVar1 = FUN_141d_2521((int)param_1,param_1._2_2_,uVar4,0,*(undefined2 *)(iVar3 + 0x12),0x414,
                          0x8b);
    FUN_141d_26de(0,(int)param_1,param_1._2_2_,0,0,uVar1,in_DX,
                  *(int *)(iVar3 + 0x12) * *(int *)(uVar4 * 0x21 + 0x19) + 10,0x8e,0);
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x29f,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(uVar4 * 0x21 + 0x1b),*(undefined2 *)(uVar4 * 0x21 + 0x1d));
    }
    else {
      uVar1 = (undefined2)((ulong)uVar4 * 0x21 >> 0x10);
      iVar2 = (int)((ulong)uVar4 * 0x21);
      uVar5 = FUN_1f48_005f((int)param_1,param_1._2_2_,*(undefined2 *)(iVar2 + 0x1b),
                            *(undefined2 *)(iVar2 + 0x1d));
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2ab,
                    (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar5,uVar1);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x282,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

