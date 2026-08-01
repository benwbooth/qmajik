/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_12f1 at 3bd6:12f1
 * Census entries: 33E6:12F1
 */


undefined2 __cdecl16far FUN_3bd6_12f1(undefined4 param_1)

{
  byte *pbVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  char *pcVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  
  uVar10 = 0x4fe3;
  uVar9 = (undefined2)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  if (*(int *)(iVar6 + 0xc) == 0x80) {
LAB_3bd6_14dd:
    uVar9 = 1;
  }
  else {
    iVar2 = FUN_174e_0573(0x14,0x4fe3);
    if (1 < iVar2) {
      iVar4 = (*(int *)(iVar6 + 0x12) - *(int *)(iVar6 + 0x12) / 3) + -1;
      *(int *)(iVar6 + 0x12) = iVar4;
      iVar2 = FUN_141d_2648(iVar6,uVar9,0x47);
      if (iVar4 == 0 && iVar2 == 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x18d,0x60a4);
      }
      iVar7 = *(int *)(iVar2 + 0x12) >> 8;
      uVar8 = *(uint *)(iVar2 + 0x12) & 0xff;
      if (*(int *)(iVar6 + 0x12) < 2) {
        FUN_1af5_0b78(iVar6,uVar9,iVar7,uVar8);
        FUN_437f_0767(iVar6,uVar9);
        pbVar1 = (byte *)((int)DAT_5057_013b + iVar7 * 100 + uVar8 * 2 + 1);
        *pbVar1 = *pbVar1 | 1;
        goto LAB_3bd6_14dd;
      }
      iVar2 = FUN_174e_0573(0x14,uVar10);
      if (iVar2 < 0xf) {
        do {
          iVar2 = FUN_174e_0573(9,uVar10);
        } while (iVar2 == 5);
        iVar4 = *(int *)(iVar2 * 2 + 0x24) + iVar7;
        uVar3 = *(int *)(iVar2 * 2 + 0x10) + uVar8;
        iVar2 = FUN_174e_2374(iVar4,uVar3);
        if (((iVar2 != 0) &&
            (iVar2 = *(int *)((int)DAT_5057_0108 + iVar4 * 400 + uVar3 * 8 + 6), iVar2 != 3)) &&
           (iVar2 != 8)) {
          FUN_1af5_0b78(iVar6,uVar9,iVar7,uVar8);
          pbVar1 = (byte *)((int)DAT_5057_013b + iVar7 * 100 + uVar8 * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
          FUN_1af5_019e(iVar4,uVar3,iVar6,uVar9);
          pcVar5 = (char *)s_broad_sword_50ae_43a2 + 5;
          pbVar1 = (byte *)((int)DAT_5057_013b + iVar4 * 100 + uVar3 * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
          iVar6 = FUN_141d_2648(iVar6,uVar9,0x47);
          if (pcVar5 == (char *)0x0 && iVar6 == 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x191,0x60a4);
          }
          *(uint *)(iVar6 + 0x12) = iVar4 * 0x100 | uVar3;
        }
      }
    }
    uVar9 = 0;
  }
  return uVar9;
}

