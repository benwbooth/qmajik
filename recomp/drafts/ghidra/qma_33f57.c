/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0767 at 437f:0767
 * Census entries: 3B8F:0767
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_437f_0767(undefined4 *param_1)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  int iVar3;
  undefined2 uVar4;
  
  if (*(int *)((undefined4 *)param_1 + 3) != 0x80) {
    while( true ) {
      if ((undefined4 *)param_1 == (undefined4 *)0x0 && param_1._2_2_ == 0) break;
      puVar1 = (undefined4 *)*param_1;
      *(undefined2 *)((undefined4 *)param_1 + 3) = 0x80;
      iVar3 = DAT_613b_01ca;
      puVar2 = DAT_613b_01c8;
      *(int *)((int)(undefined4 *)param_1 + 2) = DAT_613b_01ca;
      *(undefined4 **)param_1 = puVar2;
      if (puVar2 != (undefined4 *)0x0 || iVar3 != 0) {
        uVar4 = (undefined2)((ulong)_DAT_613b_01c8 >> 0x10);
        *(int *)((int)(undefined4 *)_DAT_613b_01c8 + 6) = param_1._2_2_;
        *(undefined4 **)((undefined4 *)_DAT_613b_01c8 + 1) = (undefined4 *)param_1;
      }
      _DAT_613b_01c8 = param_1;
      *(undefined2 *)((int)(undefined4 *)param_1 + 6) = 0;
      *(undefined2 *)((undefined4 *)param_1 + 1) = 0;
      DAT_613b_001e = DAT_613b_001e + 1;
      param_1 = puVar1;
    }
  }
  return 0;
}

