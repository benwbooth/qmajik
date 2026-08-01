/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2753 at 141d:2753
 * Census entries: 0C2D:2753
 */


undefined2 __cdecl16far FUN_141d_2753(int *param_1)

{
  int iVar1;
  undefined2 uVar2;
  
  if ((int *)param_1 != (int *)0x0 || param_1._2_2_ != 0) {
    ((int *)param_1)[1] = DAT_5057_0131._2_2_;
    *param_1 = (int)(int *)DAT_5057_0131;
    ((int *)param_1)[3] = 0;
    ((int *)param_1)[2] = 0;
    DAT_5057_0131._0_2_ = (int *)param_1;
    DAT_5057_0131._2_2_ = param_1._2_2_;
    if (*param_1 != 0 || ((int *)param_1)[1] != 0) {
      uVar2 = (undefined2)((ulong)*(undefined4 *)param_1 >> 0x10);
      iVar1 = (int)*(undefined4 *)param_1;
      *(int *)(iVar1 + 6) = param_1._2_2_;
      *(undefined2 *)(iVar1 + 4) = (int *)param_1;
    }
  }
  return 0;
}

