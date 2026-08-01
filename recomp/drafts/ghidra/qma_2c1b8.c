/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_0458 at 3bd6:0458
 * Census entries: 33E6:0458
 */


undefined2 __cdecl16far FUN_3bd6_0458(undefined4 param_1,undefined4 param_2)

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
  iVar4 = (int)param_1;
  if ((*(byte *)(iVar4 + 0x2d) & 0x80) == 0) {
    uVar6 = (undefined2)((ulong)param_2 >> 0x10);
    if (*(int *)((int)param_2 + 0xc) != 0x80) {
      iVar2 = FUN_174e_0573(2,0x4fe3);
      if (iVar2 != 1) {
        iVar2 = *(int *)((int)param_2 + 0x12);
        FUN_4625_1249(0xc);
        if (((DAT_5057_0145 == iVar5) && (DAT_5057_0143 == iVar4)) &&
           (iVar3 = FUN_174e_0573(10,uVar7), iVar3 < 4)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x2e,0x60a4);
        }
        iVar3 = FUN_3bd6_14fc(iVar4,iVar5,9);
        if ((DAT_5057_0145 != iVar5) || (DAT_5057_0143 != iVar4)) {
          iVar3 = iVar3 * 3;
        }
        if (0x5a < iVar3) {
          iVar3 = 0x5a;
        }
        iVar2 = iVar2 - (iVar2 * iVar3) / 100;
        if (iVar2 < 0) {
          iVar2 = 0;
        }
        iVar3 = FUN_174e_0573(10,uVar7);
        if (((iVar3 < 6) &&
            (piVar1 = (int *)((int)*(undefined4 *)(iVar4 + 0x14) + 0x10), *piVar1 = *piVar1 - iVar2,
            DAT_5057_0145 == iVar5)) && (DAT_5057_0143 == iVar4)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x3e,0x60a4);
        }
        if (*(int *)((int)*(undefined4 *)(iVar4 + 0x14) + 0x10) < 0) {
          FUN_1f48_1a4b(iVar4,iVar5);
          return 1;
        }
      }
      return 0;
    }
  }
  return 1;
}

