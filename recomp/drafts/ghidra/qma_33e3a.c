/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_064a at 437f:064a
 * Census entries: 3B8F:064A
 */


undefined2 __cdecl16far FUN_437f_064a(undefined2 *param_1)

{
  int iVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  undefined4 local_6;
  
  uVar3 = 0x4fe3;
  if ((undefined2 *)param_1 != (undefined2 *)0x0 || param_1._2_2_ != 0) {
    local_6 = param_1;
    for (iVar1 = 0; iVar1 < 0x10; iVar1 = iVar1 + 1) {
      uVar2 = (undefined2)((ulong)local_6 >> 0x10);
      FUN_437f_06be(*local_6,((undefined2 *)local_6)[1],uVar3);
      local_6 = (undefined2 *)CONCAT22(uVar2,(undefined2 *)local_6 + 2);
    }
    if (DAT_613b_01c6 < 99) {
      DAT_613b_01c6 = DAT_613b_01c6 + 1;
      iVar1 = DAT_613b_01c6 * 4;
      *(int *)(iVar1 + 0x24) = param_1._2_2_;
      *(undefined2 *)(iVar1 + 0x22) = (undefined2 *)param_1;
    }
    else {
      FUN_174e_061e(0x437f,0x210,0x613b);
    }
  }
  return 0;
}

