/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_1798 at 3f51:1798
 * Census entries: 3761:1798
 */


void FUN_3f51_1798(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  iVar2 = FUN_4eff_001e(0x4fe3);
  iVar3 = iVar2 % 100 + *(int *)((int)param_3 + 0x12);
  uVar4 = (undefined2)((ulong)param_2 >> 0x10);
  uVar1 = *(undefined4 *)((int)param_2 + 0x14);
  iVar2 = FUN_3bd6_2296((int)param_2,uVar4,0x41e,*(undefined1 *)((int)uVar1 + 7));
  if (iVar3 < iVar2) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x18b,0x60d9);
  }
  FUN_4625_1249(6);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x1a0,0x60d9);
}

