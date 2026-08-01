/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_0264 at 2de8:0264
 * Census entries: 25F8:0264
 */


undefined2 __cdecl16far FUN_2de8_0264(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined1 extraout_AH;
  undefined2 uVar4;
  int in_DX;
  
  iVar1 = FUN_4ef1_0006(0x4fe3);
  if ((iVar1 == 0) || (iVar1 = FUN_4eae_0003(), iVar1 != 0x1b)) {
    iVar1 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x89)
    ;
    if (in_DX == 0 && iVar1 == 0) {
      iVar1 = *(int *)((int)param_2 + 0x12);
    }
    else {
      do {
        iVar1 = FUN_174e_0573(9);
      } while (iVar1 == 5);
    }
    iVar2 = FUN_227b_0c00((int)param_1,param_1._2_2_,iVar1);
    if (iVar2 != 0) {
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
        FUN_2de8_2d71((int)param_1,param_1._2_2_);
      }
      iVar3 = FUN_141d_153a(*(undefined1 *)((int)param_1 + 0x2b),
                            *(undefined1 *)((int)param_1 + 0x2c),iVar1,4,
                            *(undefined1 *)((int)param_1 + 0x2e));
      if (iVar3 != 0) {
        FUN_141d_2a22((int)param_1,param_1._2_2_,(int)param_2,param_2._2_2_);
        goto LAB_2de8_03dc;
      }
    }
    if (iVar2 == 0) {
      FUN_141d_2a22((int)param_1,param_1._2_2_,(int)param_2,param_2._2_2_);
      FUN_141d_153a(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),iVar1,
                    4,CONCAT11(extraout_AH,*(undefined1 *)((int)param_1 + 0x2e)));
    }
    else {
      iVar1 = FUN_2de8_0669((int)param_1,param_1._2_2_,*(undefined2 *)((int)param_2 + 0x12));
      if (iVar1 < 0) {
        FUN_141d_2a22((int)param_1,param_1._2_2_,(int)param_2,param_2._2_2_);
      }
      if (0 < iVar1) {
        *(int *)((int)param_2 + 0x12) = iVar1;
      }
      if (iVar2 != 0) goto LAB_2de8_03dc;
    }
    uVar4 = 0;
  }
  else {
    FUN_141d_2a22((int)param_1,param_1._2_2_,(int)param_2,param_2._2_2_);
    *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + 1;
LAB_2de8_03dc:
    uVar4 = 1;
  }
  return uVar4;
}

