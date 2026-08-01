/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_3869 at 3f51:3869
 * Census entries: 3761:3869
 */


undefined2 __cdecl16far FUN_3f51_3869(undefined4 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  undefined2 uVar2;
  undefined4 *local_6;
  int iStack_4;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  puVar1 = (undefined4 *)*(undefined4 *)((int)param_1 + 0x14);
  while( true ) {
    local_6 = (undefined4 *)puVar1;
    iStack_4 = (int)((ulong)puVar1 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) {
      return 1;
    }
    if (((*(uint *)(local_6 + 2) & 0x8000) != 0) &&
       (*(int *)((int)local_6 + 0x12) <= *(int *)((int)param_2 + 0x12))) break;
    puVar1 = (undefined4 *)*puVar1;
  }
  FUN_141d_2ce5((int)param_1,uVar2,local_6,iStack_4,0x4fe3);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x48f,0x60d9);
}

