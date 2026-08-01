/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_2d45 at 3f51:2d45
 * Census entries: 3761:2D45
 */


void FUN_3f51_2d45(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int in_DX;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_2 >> 0x10);
  iVar1 = FUN_141d_2648(*(undefined2 *)((int)param_2 + 0x14),*(undefined2 *)((int)param_2 + 0x16),
                        0xc,0x4fe3);
  if ((in_DX != 0 || iVar1 != 0) &&
     (((*(int *)(iVar1 + 0x12) = *(int *)(iVar1 + 0x12) + *(int *)((int)param_3 + 0x12) / 6 + 1,
       6 < *(int *)(iVar1 + 0x12) || (iVar1 = FUN_174e_0573(0x14), iVar1 < 2)) &&
      (iVar1 = FUN_174e_0573(100), iVar1 < 0x33)))) {
    FUN_4625_1249(0xe);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x44e,0x60d9);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x47a,0x60d9);
}

