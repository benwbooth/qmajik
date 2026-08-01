/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_0592 at 3bd6:0592
 * Census entries: 33E6:0592
 */


undefined2 __cdecl16far FUN_3bd6_0592(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  
  uVar7 = 0x4fe3;
  iVar5 = (int)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  if ((*(byte *)(iVar3 + 0x2d) & 0x80) == 0) {
    uVar6 = (undefined2)((ulong)param_2 >> 0x10);
    iVar4 = (int)param_2;
    if ((*(int *)(iVar4 + 0xc) != 0x80) && (iVar2 = FUN_174e_0573(10,0x4fe3), 5 < iVar2)) {
      if ((DAT_5057_0145 == iVar5) && (DAT_5057_0143 == iVar3)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x4d,0x60a4);
      }
      iVar2 = (*(int *)(iVar4 + 0x12) - *(int *)(iVar4 + 0x12) / 4) + -1;
      if (iVar2 < 3) {
        FUN_141d_2a22(iVar3,iVar5,iVar4,uVar6);
      }
      else {
        *(int *)(iVar4 + 0x12) = iVar2;
        if (((DAT_5057_0145 == iVar5) && (DAT_5057_0143 == iVar3)) &&
           (iVar4 = FUN_174e_0573(10,uVar7), iVar4 < 4)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x62,0x60a4);
        }
        iVar4 = FUN_3bd6_14fc(iVar3,iVar5,0x41);
        if ((DAT_5057_0145 != iVar5) || (DAT_5057_0143 != iVar3)) {
          iVar4 = iVar4 * 3;
        }
        if (0x5a < iVar4) {
          iVar4 = 0x5a;
        }
        iVar2 = iVar2 - (iVar2 * iVar4) / 100;
        if (iVar2 < 0) {
          iVar2 = 0;
        }
        piVar1 = (int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10);
        *piVar1 = *piVar1 - iVar2;
        if (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10) < 0) {
          FUN_1f48_1a4b(iVar3,iVar5);
          goto LAB_3bd6_06d9;
        }
      }
    }
    uVar7 = 0;
  }
  else {
LAB_3bd6_06d9:
    uVar7 = 1;
  }
  return uVar7;
}

