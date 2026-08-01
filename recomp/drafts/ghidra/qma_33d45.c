/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0555 at 437f:0555
 * Census entries: 3B8F:0555
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_437f_0555(undefined4 *param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined2 uVar3;
  
  if (((undefined4 *)param_1 != (undefined4 *)0x0 || param_1._2_2_ != 0) &&
     ((*(byte *)((int)(undefined4 *)param_1 + 0x2d) & 0x80) == 0)) {
    FUN_437f_06be(*(undefined2 *)((undefined4 *)param_1 + 6),
                  *(undefined2 *)((int)(undefined4 *)param_1 + 0x1a),0x4fe3,(int)*param_1,
                  (int)((ulong)*param_1 >> 0x10));
    *(undefined2 *)((int)(undefined4 *)param_1 + 0x1a) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 6) = 0;
    FUN_437f_064a(*(undefined2 *)((undefined4 *)param_1 + 7),
                  *(undefined2 *)((int)(undefined4 *)param_1 + 0x1e));
    *(undefined2 *)((int)(undefined4 *)param_1 + 0x1e) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 7) = 0;
    FUN_437f_0767(*(undefined2 *)((undefined4 *)param_1 + 2),
                  *(undefined2 *)((int)(undefined4 *)param_1 + 10));
    *(undefined2 *)((int)(undefined4 *)param_1 + 10) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 2) = 0;
    *(undefined2 *)((int)(undefined4 *)param_1 + 0x12) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 4) = 0;
    *(undefined2 *)((int)(undefined4 *)param_1 + 0xe) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 3) = 0;
    *(undefined1 *)((int)(undefined4 *)param_1 + 0x2d) = 0x80;
    iVar2 = DAT_613b_01d6;
    puVar1 = DAT_613b_01d4;
    *(int *)((int)(undefined4 *)param_1 + 2) = DAT_613b_01d6;
    *(undefined4 **)param_1 = puVar1;
    if (puVar1 != (undefined4 *)0x0 || iVar2 != 0) {
      uVar3 = (undefined2)((ulong)_DAT_613b_01d4 >> 0x10);
      *(int *)((int)(undefined4 *)_DAT_613b_01d4 + 6) = param_1._2_2_;
      *(undefined4 **)((undefined4 *)_DAT_613b_01d4 + 1) = (undefined4 *)param_1;
    }
    _DAT_613b_01d4 = param_1;
    *(undefined2 *)((int)(undefined4 *)param_1 + 6) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 1) = 0;
    DAT_613b_01b6 = DAT_613b_01b6 + 1;
  }
  return 0;
}

