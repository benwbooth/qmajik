/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_1add at 3f51:1add
 * Census entries: 3761:1ADD
 */


undefined2 __cdecl16far FUN_3f51_1add(undefined4 param_1)

{
  int iVar1;
  
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x233,0x60d9);
  }
  iVar1 = FUN_3bd6_2237((int)param_1,param_1._2_2_,0x4fe3);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar1;
  return 1;
}

