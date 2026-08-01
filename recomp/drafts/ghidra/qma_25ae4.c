/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0624 at 354c:0624
 * Census entries: 2D5C:0624
 */


undefined2 __cdecl16far FUN_354c_0624(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  if (((*(byte *)(iVar1 + 0x2d) & 0x80) == 0) &&
     (*(int *)(iVar1 + 0xc) != 0 || *(int *)(iVar1 + 0xe) != 0)) {
    if (((int)param_2 == 0 && param_2._2_2_ == 0) || (*(int *)((int)param_2 + 0xc) != 0x80)) {
      FUN_3f51_41f9(iVar1,uVar2,1,0x4fe3);
      *(undefined2 *)(iVar1 + 0xe) = 0;
      *(undefined2 *)(iVar1 + 0xc) = 0;
      *(undefined2 *)(iVar1 + 0x12) = 0;
      *(undefined2 *)(iVar1 + 0x10) = 0;
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0xdf,0x5f81);
    }
  }
  return 1;
}

