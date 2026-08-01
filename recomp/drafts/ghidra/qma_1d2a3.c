/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_16e3 at 2bbc:16e3
 * Census entries: 23CC:16E3
 */


undefined2 __cdecl16far FUN_2bbc_16e3(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  if ((*(byte *)(iVar3 + 0x2d) & 2) == 0) {
    if (*(int *)((int)param_2 + 0x12) == 0) goto LAB_2bbc_1756;
    if (*(int *)((int)param_2 + 0x12) < 1) goto LAB_2bbc_1756;
    if (9 < *(int *)((int)param_2 + 0x12)) goto LAB_2bbc_1756;
    iVar1 = *(int *)((int)param_2 + 0x12);
    while (iVar1 == 5) {
LAB_2bbc_1756:
      iVar1 = FUN_174e_0573(9,uVar5);
      *(int *)((int)param_2 + 0x12) = iVar1;
    }
    iVar1 = FUN_227b_0c00(iVar3,uVar4,*(undefined2 *)((int)param_2 + 0x12));
    if (iVar1 == 0) {
      *(int *)(iVar3 + 0x24) = *(int *)(iVar3 + 0x24) + 1;
    }
    else {
      iVar2 = FUN_174e_0573(100);
      if (0x14 < iVar2) {
        return 1;
      }
    }
    if (*(int *)(iVar3 + 0xc) == 0 && *(int *)(iVar3 + 0xe) == 0) {
      if (*(int *)(iVar3 + 0x10) == 0 && *(int *)(iVar3 + 0x12) == 0) {
        iVar1 = FUN_141d_0abb(iVar3,uVar4);
      }
      if ((iVar1 == 0) && (*(int *)(iVar3 + 0x10) == 0 && *(int *)(iVar3 + 0x12) == 0)) {
        iVar1 = 1;
        while( true ) {
          if (9 < iVar1) {
            return 1;
          }
          iVar2 = FUN_174e_0573(9);
          if (iVar2 == 5) {
            iVar2 = 6;
          }
          if (*(int *)((int)DAT_5057_0108 +
                       ((uint)*(byte *)(iVar3 + 0x2b) + *(int *)(iVar2 * 2 + 0x24)) * 400 +
                       ((uint)*(byte *)(iVar3 + 0x2c) + *(int *)(iVar2 * 2 + 0x10)) * 8 + 6) == 2)
          break;
          iVar1 = iVar1 + 1;
        }
        *(int *)((int)param_2 + 0x12) = iVar2;
        return 1;
      }
    }
    FUN_141d_2a22(iVar3,uVar4,(int)param_2,param_2._2_2_);
  }
  else {
    if ((*(int *)(iVar3 + 0xc) == 0 && *(int *)(iVar3 + 0xe) == 0) &&
       (iVar1 = FUN_141d_0abb(iVar3,uVar4), iVar1 != 0)) {
      FUN_141d_2a22(iVar3,uVar4,(int)param_2,param_2._2_2_);
    }
    FUN_3844_0008(iVar3,uVar4);
  }
  return 1;
}

