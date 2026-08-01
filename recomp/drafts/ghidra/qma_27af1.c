/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_2631 at 354c:2631
 * Census entries: 2D5C:2631
 */


undefined2 __cdecl16far FUN_354c_2631(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  undefined2 uVar6;
  
  uVar6 = 0x4fe3;
  uVar4 = (undefined2)((ulong)param_2 >> 0x10);
  iVar2 = *(int *)((int)param_2 + 8);
  iVar3 = (int)param_1;
  iVar5 = (int)((ulong)param_1 >> 0x10);
  if (iVar2 == -0x7f79) {
    if (*(byte *)(iVar3 + 0x2f) < 6) {
      return 0;
    }
  }
  else if (iVar2 == -0x7f78) {
    if (2 < *(byte *)(iVar3 + 0x2f)) {
      return 0;
    }
  }
  else if (iVar2 == -0x7f77) {
    if (*(char *)(iVar3 + 0x27) != '\v') {
      return 0;
    }
    if (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10) <
        *(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0xe) / 3) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x56e,0x5f81,0x4fe3);
    }
  }
  iVar2 = FUN_174e_0573(*(undefined2 *)((int)param_2 + 0x12));
  piVar1 = (int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10);
  *piVar1 = *piVar1 - (iVar2 + 5);
  if ((DAT_5057_0145 == iVar5) && (DAT_5057_0143 == iVar3)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x584,0x5f81,uVar6);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x598,0x5f81,uVar6);
}

